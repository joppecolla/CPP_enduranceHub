// Vereiste 57: usage of OpenGL or other 3D engine
// Deze klasse tekent het weeroppervlak van de wedstrijdsimulator met OpenGL (QOpenGLWidget). De twee horizontale
// assen zijn de temperatuur en de windsnelheid, de hoogte is je verwachte eindtijd. Zo zie je in één beeld hoe
// warmte en tegenwind samen werken (de heuvel stijgt het sterkst in de hoek met hitte én veel wind) en waar je
// huidige instelling ligt (het donkere bolletje). Het gaat om echte 3D en niet om een grafiek met perspectief:
// - de hoekpunten en driehoeken worden in buffers in het grafische geheugen gezet (QOpenGLBuffer,
//   QOpenGLVertexArrayObject) en getekend met een eigen vertex- en fragmentshader (QOpenGLShaderProgram);
// - een projectiematrix met perspectief, een diepte-buffer voor wat voor en achter ligt, en een camera die je met
//   de muis om het oppervlak draait en in- of uitzoomt;
// - de getallen komen uit WeatherSurface (src/engines), die zonder venster getest wordt (tests/test_weathersurface.cpp).
#include "ui/surfacewidget3d.h"

#include <QMatrix4x4>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <QDebug>

#include <algorithm>
#include <cmath>

#include "engines/RaceSimulatorEngine.h"

namespace endurancehub {

namespace {

const char* kVertexShader = R"(
    attribute highp vec3 position;
    attribute lowp vec3 color;
    uniform highp mat4 mvp;
    varying lowp vec3 vColor;
    void main() {
        vColor = color;
        gl_Position = mvp * vec4(position, 1.0);
    }
)";

// overrideColor en overrideAmount laten de lijnen en het bolletje een vaste kleur krijgen in plaats van de hoogtekleur
const char* kFragmentShader = R"(
    varying lowp vec3 vColor;
    uniform lowp vec3 overrideColor;
    uniform lowp float overrideAmount;
    uniform lowp float alpha;
    void main() {
        gl_FragColor = vec4(mix(vColor, overrideColor, overrideAmount), alpha);
    }
)";

constexpr float kHeightScale = 0.8f;   // het oppervlak is iets lager dan breed, dat oogt rustiger

} // namespace

SurfaceWidget3D::SurfaceWidget3D(QWidget* parent) : QOpenGLWidget(parent) {
    setMinimumHeight(300);
    setToolTip("Sleep om te draaien, scroll om te zoomen, dubbelklik om terug te zetten");
}

void SurfaceWidget3D::setSurface(const WeatherSurfaceGrid& grid, double tempC, double windKmh) {
    grid_ = grid;
    markerTempC_ = tempC;
    markerWindKmh_ = windKmh;
    hasSurface_ = true;
    geometryDirty_ = true;
    update();
}

void SurfaceWidget3D::resetView() {
    yawDeg_ = 35.0f;
    pitchDeg_ = 30.0f;
    distance_ = 3.7f;
    update();
}

void SurfaceWidget3D::rebuildGeometry() {
    vertices_ = WeatherSurface::buildVertices(grid_);
    indices_.clear();
    const int surfaceVertexCount = static_cast<int>(vertices_.size());
    surfaceVertexCount_ = surfaceVertexCount;

    // 1. het oppervlak zelf
    surfaceTriFirst_ = 0;
    indices_ = WeatherSurface::buildTriangleIndices(grid_);
    surfaceTriCount_ = static_cast<int>(indices_.size());

    // 2. rasterlijnen over het oppervlak, zodat de vorm zichtbaar blijft
    wireFirst_ = static_cast<int>(indices_.size());
    for (int wi = 0; wi < grid_.windSteps; ++wi) {
        for (int ti = 0; ti < grid_.tempSteps; ++ti) {
            const unsigned int i = static_cast<unsigned int>(wi * grid_.tempSteps + ti);
            if (ti + 1 < grid_.tempSteps) {
                indices_.push_back(i);
                indices_.push_back(i + 1);
            }
            if (wi + 1 < grid_.windSteps) {
                indices_.push_back(i);
                indices_.push_back(i + static_cast<unsigned int>(grid_.tempSteps));
            }
        }
    }
    wireCount_ = static_cast<int>(indices_.size()) - wireFirst_;

    // 3. het kader op de vloer; twee randen hebben een eigen kleur als aanduiding van de assen:
    //    oranje = temperatuur (van links naar rechts), paars = wind (van voor naar achter)
    struct FloorEdge { float x0, z0, x1, z1, r, g, b; };
    const FloorEdge edges[4] = {
        {-1.0f, -1.0f, 1.0f, -1.0f, 0.85f, 0.47f, 0.02f},   // temperatuur-as
        {-1.0f, -1.0f, -1.0f, 1.0f, 0.49f, 0.23f, 0.93f},   // wind-as
        {1.0f, -1.0f, 1.0f, 1.0f, 0.6f, 0.65f, 0.7f},
        {-1.0f, 1.0f, 1.0f, 1.0f, 0.6f, 0.65f, 0.7f},
    };
    const float y0 = -0.01f;
    floorFirst_ = static_cast<int>(indices_.size());
    for (const FloorEdge& e : edges) {
        // een lijn van 1 pixel valt bijna weg; daarom een smalle strook (twee driehoeken) van 0,04 breed
        const float dx = e.x1 - e.x0;
        const float dz = e.z1 - e.z0;
        const float len = std::sqrt(dx * dx + dz * dz);
        const float px = -dz / len * 0.02f;
        const float pz = dx / len * 0.02f;
        const unsigned int base = static_cast<unsigned int>(vertices_.size());
        vertices_.push_back({e.x0 - px, y0, e.z0 - pz, e.r, e.g, e.b});
        vertices_.push_back({e.x0 + px, y0, e.z0 + pz, e.r, e.g, e.b});
        vertices_.push_back({e.x1 - px, y0, e.z1 - pz, e.r, e.g, e.b});
        vertices_.push_back({e.x1 + px, y0, e.z1 + pz, e.r, e.g, e.b});
        const unsigned int quad[6] = {0, 1, 2, 2, 1, 3};
        for (unsigned int q : quad) {
            indices_.push_back(base + q);
        }
    }
    floorCount_ = static_cast<int>(indices_.size()) - floorFirst_;

    // 4. het bolletje: een kleine achtvlak op de plek van de huidige instelling
    markerFirst_ = static_cast<int>(indices_.size());
    if (surfaceVertexCount > 0) {
        const SurfaceVertex m = WeatherSurface::markerAt(grid_, markerTempC_, markerWindKmh_);
        const float rx = 0.06f;
        const float ry = rx / kHeightScale;
        const unsigned int base = static_cast<unsigned int>(vertices_.size());
        vertices_.push_back({m.x + rx, m.y, m.z, 1, 1, 1});   // 0: +x
        vertices_.push_back({m.x - rx, m.y, m.z, 1, 1, 1});   // 1: -x
        vertices_.push_back({m.x, m.y + ry, m.z, 1, 1, 1});   // 2: +y
        vertices_.push_back({m.x, m.y - ry, m.z, 1, 1, 1});   // 3: -y
        vertices_.push_back({m.x, m.y, m.z + rx, 1, 1, 1});   // 4: +z
        vertices_.push_back({m.x, m.y, m.z - rx, 1, 1, 1});   // 5: -z
        const unsigned int faces[8][3] = {{0, 2, 4}, {4, 2, 1}, {1, 2, 5}, {5, 2, 0},
                                          {4, 3, 0}, {1, 3, 4}, {5, 3, 1}, {0, 3, 5}};
        for (const auto& f : faces) {
            indices_.push_back(base + f[0]);
            indices_.push_back(base + f[1]);
            indices_.push_back(base + f[2]);
        }
    }
    markerCount_ = static_cast<int>(indices_.size()) - markerFirst_;
}

void SurfaceWidget3D::uploadGeometry() {
    vao_.bind();
    vertexBuffer_.bind();
    vertexBuffer_.allocate(vertices_.data(), static_cast<int>(vertices_.size() * sizeof(SurfaceVertex)));
    indexBuffer_.bind();
    indexBuffer_.allocate(indices_.data(), static_cast<int>(indices_.size() * sizeof(unsigned int)));

    program_.bind();
    const int posLoc = program_.attributeLocation("position");
    const int colLoc = program_.attributeLocation("color");
    program_.enableAttributeArray(posLoc);
    program_.enableAttributeArray(colLoc);
    program_.setAttributeBuffer(posLoc, GL_FLOAT, offsetof(SurfaceVertex, x), 3, sizeof(SurfaceVertex));
    program_.setAttributeBuffer(colLoc, GL_FLOAT, offsetof(SurfaceVertex, r), 3, sizeof(SurfaceVertex));
    program_.release();
    vao_.release();
}

void SurfaceWidget3D::initializeGL() {
    initializeOpenGLFunctions();

    if (!program_.addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader)
        || !program_.addShaderFromSourceCode(QOpenGLShader::Fragment, kFragmentShader)
        || !program_.link()) {
        qWarning() << "3D-weeroppervlak: shaders konden niet gebouwd worden:" << program_.log();
        return;
    }
    vao_.create();
    vertexBuffer_.create();
    indexBuffer_.create();
    glReady_ = true;
}

void SurfaceWidget3D::resizeGL(int width, int height) {
    aspect_ = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
}

void SurfaceWidget3D::drawRange(GLenum mode, int firstIndex, int count) {
    if (count <= 0) {
        return;
    }
    glDrawElements(mode, count, GL_UNSIGNED_INT,
                   reinterpret_cast<const void*>(static_cast<quintptr>(firstIndex) * sizeof(unsigned int)));
}

void SurfaceWidget3D::paintGL() {
    glClearColor(0.973f, 0.98f, 0.988f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!glReady_ || !hasSurface_) {
        return;
    }
    if (geometryDirty_) {
        rebuildGeometry();
        uploadGeometry();
        geometryDirty_ = false;
    }
    if (vertices_.empty()) {
        return;
    }

    QMatrix4x4 projection;
    projection.perspective(40.0f, aspect_, 0.1f, 50.0f);
    QMatrix4x4 view;
    view.translate(0.0f, 0.0f, -distance_);
    view.rotate(pitchDeg_, 1.0f, 0.0f, 0.0f);
    view.rotate(yawDeg_, 0.0f, 1.0f, 0.0f);
    QMatrix4x4 model;
    model.scale(1.0f, kHeightScale, 1.0f);
    model.translate(0.0f, -0.5f, 0.0f);   // midden van de hoogte in het centrum van het beeld

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    vao_.bind();
    program_.bind();
    program_.setUniformValue("mvp", projection * view * model);

    // oppervlak (met een kleine verschuiving zodat de lijnen er netjes bovenop liggen)
    program_.setUniformValue("overrideColor", QVector3D(0, 0, 0));
    program_.setUniformValue("overrideAmount", 0.0f);
    program_.setUniformValue("alpha", 1.0f);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    drawRange(GL_TRIANGLES, surfaceTriFirst_, surfaceTriCount_);
    glDisable(GL_POLYGON_OFFSET_FILL);

    // rasterlijnen
    program_.setUniformValue("overrideColor", QVector3D(0.1f, 0.15f, 0.25f));
    program_.setUniformValue("overrideAmount", 1.0f);
    program_.setUniformValue("alpha", 0.28f);
    drawRange(GL_LINES, wireFirst_, wireCount_);

    // kader op de vloer
    program_.setUniformValue("overrideAmount", 0.0f);
    program_.setUniformValue("alpha", 1.0f);
    glDisable(GL_DEPTH_TEST);   // de assen blijven zichtbaar, ook als het oppervlak ervoor staat
    drawRange(GL_TRIANGLES, floorFirst_, floorCount_);
    glEnable(GL_DEPTH_TEST);

    // bolletje van de huidige instelling
    program_.setUniformValue("overrideColor", QVector3D(0.06f, 0.09f, 0.16f));
    program_.setUniformValue("overrideAmount", 1.0f);
    drawRange(GL_TRIANGLES, markerFirst_, markerCount_);

    program_.release();
    vao_.release();
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);

    drawLabels(projection * view * model);
}

// Tekent de tekst in het beeld met QPainter, boven op het OpenGL-beeld. Elk label hoort bij een punt in de 3D-ruimte;
// dat punt wordt met dezelfde matrix als het oppervlak naar een plek op het scherm omgerekend.
void SurfaceWidget3D::drawLabels(const QMatrix4x4& mvp) {
    if (surfaceVertexCount_ <= 0) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    QFont font = painter.font();
    font.setPixelSize(12);
    font.setBold(true);
    painter.setFont(font);

    auto drawLabel = [&](const QString& text, float x, float y, float z, const QColor& textColor, bool pill) {
        const QVector4D clip = mvp * QVector4D(x, y, z, 1.0f);
        if (clip.w() <= 0.0f) {
            return;   // achter de camera
        }
        const QPointF p((clip.x() / clip.w() * 0.5f + 0.5f) * width(),
                        (1.0f - (clip.y() / clip.w() * 0.5f + 0.5f)) * height());
        const QRectF box = QFontMetricsF(font).boundingRect(text).adjusted(-6, -3, 6, 3);
        const QRectF rect(p.x() - box.width() / 2.0, p.y() - box.height() / 2.0, box.width(), box.height());
        if (pill) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(textColor);
            painter.drawRoundedRect(rect, 6, 6);
            painter.setPen(Qt::white);
        } else {
            painter.setPen(textColor);
        }
        painter.drawText(rect, Qt::AlignCenter, text);
    };

    // legenda met de assen, vast linksboven (labels die aan de vloer vastzitten verdwijnen vaak achter het oppervlak)
    const QColor tempColor(180, 83, 9);     // donkerder oranje, beter leesbaar dan de rand zelf
    const QColor windColor(109, 40, 217);
    const QString tempText = QString("Temperatuur: %1 tot %2 °C  (oranje rand)")
                                 .arg(grid_.tempMinC, 0, 'f', 0).arg(grid_.tempMaxC, 0, 'f', 0);
    const QString windText = QString("Wind tegen: %1 tot %2 km/u  (paarse rand)")
                                 .arg(grid_.windMinKmh, 0, 'f', 0).arg(grid_.windMaxKmh, 0, 'f', 0);
    const QString heightText = QString("Hoogte: verwachte eindtijd (%1 tot %2)")
                                   .arg(RaceSimulatorEngine::formatDurationHms(grid_.minSeconds),
                                        RaceSimulatorEngine::formatDurationHms(grid_.maxSeconds));
    const QFontMetricsF fm(font);
    const double textWidth = std::max({fm.horizontalAdvance(tempText), fm.horizontalAdvance(windText),
                                       fm.horizontalAdvance(heightText)});
    const QRectF legend(10, 10, textWidth + 36, 3 * 20 + 10);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 215));
    painter.drawRoundedRect(legend, 8, 8);
    const QString lines[3] = {tempText, windText, heightText};
    const QColor colors[3] = {tempColor, windColor, QColor(51, 65, 85)};
    for (int i = 0; i < 3; ++i) {
        const double y = legend.top() + 5 + i * 20;
        painter.setBrush(colors[i]);
        painter.drawRoundedRect(QRectF(legend.left() + 10, y + 7, 10, 5), 2, 2);
        painter.setPen(colors[i]);
        painter.drawText(QRectF(legend.left() + 26, y, textWidth + 4, 20), Qt::AlignVCenter | Qt::AlignLeft, lines[i]);
        painter.setPen(Qt::NoPen);
    }

    // het snelste en traagste punt van het oppervlak
    int lowest = 0;
    int highest = 0;
    for (int i = 1; i < surfaceVertexCount_; ++i) {
        if (vertices_[i].y < vertices_[lowest].y) lowest = i;
        if (vertices_[i].y > vertices_[highest].y) highest = i;
    }
    const float lift = 0.12f / kHeightScale;
    drawLabel("snelst " + RaceSimulatorEngine::formatDurationHms(grid_.minSeconds),
              vertices_[lowest].x, vertices_[lowest].y + lift, vertices_[lowest].z, QColor(2, 132, 199), false);
    drawLabel("traagst " + RaceSimulatorEngine::formatDurationHms(grid_.maxSeconds),
              vertices_[highest].x, vertices_[highest].y + lift, vertices_[highest].z, QColor(185, 28, 28), false);

    // de tijd op je huidige instelling, bij het bolletje
    const SurfaceVertex m = WeatherSurface::markerAt(grid_, markerTempC_, markerWindKmh_);
    drawLabel(RaceSimulatorEngine::formatDurationHms(WeatherSurface::secondsAt(grid_, markerTempC_, markerWindKmh_)),
              m.x, m.y + 0.2f / kHeightScale, m.z, QColor(15, 23, 42), true);
}

void SurfaceWidget3D::mousePressEvent(QMouseEvent* event) {
    lastMousePos_ = event->pos();
}

void SurfaceWidget3D::mouseMoveEvent(QMouseEvent* event) {
    if (!(event->buttons() & Qt::LeftButton)) {
        return;
    }
    const QPoint delta = event->pos() - lastMousePos_;
    lastMousePos_ = event->pos();
    yawDeg_ += delta.x() * 0.5f;
    pitchDeg_ = std::clamp(pitchDeg_ + delta.y() * 0.5f, 5.0f, 85.0f);
    update();
}

void SurfaceWidget3D::wheelEvent(QWheelEvent* event) {
    distance_ = std::clamp(distance_ * std::pow(0.9985f, static_cast<float>(event->angleDelta().y())), 1.6f, 8.0f);
    update();
    event->accept();
}

void SurfaceWidget3D::mouseDoubleClickEvent(QMouseEvent*) {
    resetView();
}

} // namespace endurancehub
