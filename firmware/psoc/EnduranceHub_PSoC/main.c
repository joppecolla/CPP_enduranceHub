/******************************************************************************
* File Name:   main.c
*
* Description: Firmware van EnduranceHub voor het PSoC 6 WiFi-BT Pioneer Kit (CY8CKIT-062-WiFi-BT).
*              Gebaseerd op het HAL Hello World-voorbeeld van Infineon (zelfde initialisatie van
*              de debug-UART met retarget-io); de rest is eigen code.
*
* Related Document: See README.md
*
*
*******************************************************************************
* Copyright 2022-2024, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

/*
 * Vereiste 59: project that communicates (e.g. UART, BT) with hardware
 *
 * Het bord praat met de Qt-app via UART over de USB-kabel (KitProg3, 115200 baud, 8N1).
 * Het protocol staat in src/models/PsocProtocol.h van de app; elke boodschap is één regel.
 *
 * Stap 1 (deze versie): RGB-LED en knop, nog geen scherm.
 *   app -> bord:  READY:<score>   de RGB-LED toont de gereedheid, het bord antwoordt ACK:<score>
 *                                   score onder 55        : rood    (herstel nodig)
 *                                   score 55 tot en met 77: oranje  (matig klaar: rood volledig, groen zwak via PWM)
 *                                   score 78 of hoger     : groen   (hoog klaar)
 *                                 Dezelfde grenzen als het label bij de gereedheidsmeter in de app (Start-tab).
 *   bord -> app:  ACK:<score>     bevestiging van READY
 *                 BTN             de gebruikersknop (SW2) is ingedrukt
 *                 LOG:<tekst>     melding van de firmware (de app negeert die)
 * Andere regels (WORKOUT, RECOVERY) worden nu nog beantwoord met LOG:niet-ondersteund; die komen met het scherm.
 * Zolang er nog geen READY ontvangen is, is de LED uit.
 *
 * Regeleinden: het bord stuurt "\r\n" (dan staat de tekst ook in een gewone terminal netjes onder elkaar; de app
 * negeert de '\r'). Het bord accepteert zowel '\r' (Enter in een terminal) als '\n' als einde van een regel.
 * Er wordt niet met printf gewerkt, enkel met cyhal_uart_putc, zodat er geen losse tekst tussen het protocol komt.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cyhal.h"
#include "cybsp.h"
#include "cy_retarget_io.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define LINE_MAX_LENGTH       64u
#define SCORE_ORANGE_FROM     55      /* vanaf deze score oranje (matig klaar) */
#define SCORE_GREEN_FROM      78      /* vanaf deze score groen (hoog klaar) */
#define DEBOUNCE_TICKS        40      /* ongeveer 40 ms; elke lus duurt ongeveer 1 ms (wachttijd van getc) */

/* Oranje = rood volledig aan + groen zwak. De groene LED is veel feller dan de rode, dus rood + groen allebei
 * volledig geeft geel-groen. Is het nog te geel: verlaag dit getal; is het te rood: verhoog het. */
#define ORANGE_GREEN_PERCENT  12
#define LED_PWM_FREQUENCY_HZ  1000u


/*******************************************************************************
* Hulpfuncties voor de UART
*******************************************************************************/
static void send_text(const char *text)
{
    for (; *text != '\0'; ++text)
    {
        cyhal_uart_putc(&cy_retarget_io_uart_obj, (uint8_t)*text);
    }
}

/* Stuurt een tekst gevolgd door het regeleinde "\r\n". */
static void send_line(const char *text)
{
    send_text(text);
    send_text("\r\n");
}

static void send_ack(int score)
{
    char buffer[LINE_MAX_LENGTH];
    snprintf(buffer, sizeof(buffer), "ACK:%d", score);
    send_line(buffer);
}


/*******************************************************************************
* RGB-LED
*******************************************************************************/
/* De groene LED hangt aan een PWM, zodat hij ook zwak kan branden (nodig voor oranje). */
static cyhal_pwm_t green_pwm;

/* Helderheid van groen in procenten (0 = uit, 100 = volledig). De LED's op het bord zijn "active low" als
 * CYBSP_LED_STATE_ON 0 is: dan brandt de LED als de pin laag is, en moet de PWM-duty omgekeerd worden. */
static void set_green_percent(unsigned int brightness)
{
#if (CYBSP_LED_STATE_ON == 0)
    const unsigned int duty = 100u - brightness;
#else
    const unsigned int duty = brightness;
#endif
    cyhal_pwm_set_duty_cycle(&green_pwm, (float)duty, LED_PWM_FREQUENCY_HZ);
}

static void set_red(bool on)
{
    cyhal_gpio_write(CYBSP_LED_RGB_RED, on ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF);
}

/* Rood = niet klaar, oranje (rood + zwak groen) = deels klaar, groen = klaar. */
static void show_readiness(int score)
{
    if (score >= SCORE_GREEN_FROM)       { set_red(false); set_green_percent(100); }
    else if (score >= SCORE_ORANGE_FROM) { set_red(true);  set_green_percent(ORANGE_GREEN_PERCENT); }
    else                                 { set_red(true);  set_green_percent(0); }
}


/*******************************************************************************
* Verwerkt één volledige regel (zonder regeleinde).
*******************************************************************************/
static void handle_line(const char *line)
{
    static const char ready_prefix[] = "READY:";
    const size_t prefix_length = sizeof(ready_prefix) - 1u;

    if (strncmp(line, ready_prefix, prefix_length) == 0)
    {
        char *end = NULL;
        long score = strtol(line + prefix_length, &end, 10);
        if (end == line + prefix_length)
        {
            send_line("LOG:ongeldige score");
            return;
        }
        if (score < 0)   { score = 0; }
        if (score > 100) { score = 100; }

        show_readiness((int)score);
        send_ack((int)score);
    }
    else if (strncmp(line, "WORKOUT:", 8) == 0 || strncmp(line, "RECOVERY:", 9) == 0)
    {
        send_line("LOG:niet-ondersteund");   /* volgt met het scherm */
    }
    else
    {
        send_line("LOG:onbekend");
    }
}


/*******************************************************************************
* Function Name: main
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;

#if defined (CY_DEVICE_SECURE)
    cyhal_wdt_t wdt_obj;

    /* Clear watchdog timer so that it doesn't trigger a reset */
    result = cyhal_wdt_init(&wdt_obj, cyhal_wdt_get_max_timeout_ms());
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    cyhal_wdt_free(&wdt_obj);
#endif /* #if defined (CY_DEVICE_SECURE) */

    /* Initialize the device and board peripherals */
    result = cybsp_init();

    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize retarget-io to use the debug UART port */
    result = cy_retarget_io_init_fc(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX,
            CYBSP_DEBUG_UART_CTS,CYBSP_DEBUG_UART_RTS,CY_RETARGET_IO_BAUDRATE);

    /* retarget-io init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Rode LED (gewone pin, uit), groene LED (PWM, uit) en de knop (met pull-up: ingedrukt = 0) */
    result = cyhal_gpio_init(CYBSP_LED_RGB_RED, CYHAL_GPIO_DIR_OUTPUT,
                             CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF);
    if (result == CY_RSLT_SUCCESS)
    {
        result = cyhal_pwm_init(&green_pwm, CYBSP_LED_RGB_GREEN, NULL);
    }
    if (result == CY_RSLT_SUCCESS)
    {
        set_green_percent(0);
        result = cyhal_pwm_start(&green_pwm);
    }
    if (result == CY_RSLT_SUCCESS)
    {
        result = cyhal_gpio_init(CYBSP_USER_BTN, CYHAL_GPIO_DIR_INPUT,
                                 CYHAL_GPIO_DRIVE_PULLUP, CYBSP_BTN_OFF);
    }

    /* GPIO init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    send_line("LOG:PSoC klaar");

    char line[LINE_MAX_LENGTH];
    uint32_t length = 0;
    bool last_pressed = false;
    uint32_t debounce = 0;

    for (;;)
    {
        /* Een teken lezen, met 1 ms wachttijd; zo blijft de knop ook gecontroleerd worden. */
        uint8_t c = 0;
        if (cyhal_uart_getc(&cy_retarget_io_uart_obj, &c, 1) == CY_RSLT_SUCCESS)
        {
            if (c == '\n' || c == '\r')
            {
                if (length > 0)                 /* lege regels (bv. het tweede teken van \r\n) overslaan */
                {
                    line[length] = '\0';
                    handle_line(line);
                    length = 0;
                }
            }
            else if (length < LINE_MAX_LENGTH - 1u)
            {
                line[length++] = (char)c;
            }
            else
            {
                length = 0;                     /* te lange regel: weggooien */
                send_line("LOG:regel te lang");
            }
        }

        /* Knop: één BTN per indrukken, met een korte pauze tegen contactdender */
        if (debounce > 0)
        {
            --debounce;
        }
        else
        {
            const bool pressed = (cyhal_gpio_read(CYBSP_USER_BTN) == CYBSP_BTN_PRESSED);
            if (pressed && !last_pressed)
            {
                send_line("BTN");
                debounce = DEBOUNCE_TICKS;
            }
            last_pressed = pressed;
        }
    }
}

/* [] END OF FILE */
