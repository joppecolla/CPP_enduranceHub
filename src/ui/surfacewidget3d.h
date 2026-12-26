#pragma once

#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QMatrix4x4>
#include <QPoint>

#include <vector>

#include "engines/WeatherSurface.h"

namespace endurancehub {

// 3D-weergave van het weeroppervlak uit de wedstrijdsimulator, getekend met OpenGL. De widget rekent niets uit:
// de hoekpunten en driehoeken komen klaar uit WeatherSurface (die zonder venster getest wordt), deze klasse
// zet ze in grafische geheugenbuffers en tekent ze met een eigen shaderprogramma.
// Muis: slepen draait het oppervlak, het wiel zoomt, dubbelklikken zet de weergave terug.
class SurfaceWidget3D : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit SurfaceWidget3D(QWidget* parent = nullptr);

    // Vervangt het getoonde oppervlak. tempC en windKmh bepalen waar het bolletje (de huidige instelling) ligt.
    void setSurface(const WeatherSurfaceGrid& grid, double tempC, double windKmh);

    QSize sizeHint() const override { return QSize(640, 360); }

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    void resetView();
    void rebuildGeometry();
    void uploadGeometry();
    void drawRange(GLenum mode, int firstIndex, int count);
    void drawLabels(const QMatrix4x4& mvp);

    WeatherSurfaceGrid grid_;
    double markerTempC_ = 0.0;
    double markerWindKmh_ = 0.0;
    bool hasSurface_ = false;
    bool geometryDirty_ = false;

    // Alles staat in één hoekpuntbuffer en één indexbuffer; de vier delen hieronder zijn stukken daarvan.
    std::vector<SurfaceVertex> vertices_;
    std::vector<unsigned int> indices_;
    int surfaceVertexCount_ = 0;
    int surfaceTriFirst_ = 0, surfaceTriCount_ = 0;
    int wireFirst_ = 0, wireCount_ = 0;
    int floorFirst_ = 0, floorCount_ = 0;
    int markerFirst_ = 0, markerCount_ = 0;

    QOpenGLShaderProgram program_;
    QOpenGLBuffer vertexBuffer_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer indexBuffer_{QOpenGLBuffer::IndexBuffer};
    QOpenGLVertexArrayObject vao_;
    bool glReady_ = false;

    float yawDeg_ = 35.0f;
    float pitchDeg_ = 30.0f;
    float distance_ = 3.2f;
    float aspect_ = 1.0f;
    QPoint lastMousePos_;
};

} // namespace endurancehub
