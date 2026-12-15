/* gpsp4cute

 * Copyright (C) 2010 Summeli <summeli@summeli.fi>
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */
#include "controlsettings.h"
#include <QSettings>

controlsettings::controlsettings(int dpadSettings, int hiddenABButtons, int touchScale, int buttonOpacity, QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    ui.dpadSettings->setCurrentIndex(dpadSettings);
    Q_UNUSED(hiddenABButtons);
    ui.touchScale->setValue(touchScale);
    ui.overlayTransparency->setValue(qBound(0, buttonOpacity, 4));

    connect(ui.keyconfigButton, SIGNAL(clicked()), this, SLOT(keyConfig()));
    connect(ui.dpadSettings, SIGNAL(currentIndexChanged(int)), this, SLOT(setDPadSettings(int)));\n    connect(ui.touchScale, SIGNAL(valueChanged(int)), this, SLOT(setTouchScale(int)));
    connect(ui.touchScale, SIGNAL(valueChanged(int)), this, SLOT(setTouchScale(int)));
    connect(ui.overlayTransparency, SIGNAL(valueChanged(int)), this, SLOT(setOverlayTransparency(int)));
    connect(ui.editTouchLayoutButton, SIGNAL(clicked()), this, SLOT(editTouchLayout()));
    connect(ui.resetTouchLayoutButton, SIGNAL(clicked()), this, SLOT(resetTouchLayout()));
}

controlsettings::~controlsettings()
{
}

void controlsettings::keyConfig()
{
    emit(runkeyconfig());
}

void controlsettings::setDPadSettings(int settings)
{
    emit(dpadSettings(settings));
}

void controlsettings::setButtonSettings(int settings)
{
    emit(buttonSettings(settings));
}

void controlsettings::setTouchScale(int scale)
{
    emit(touchScale(scale));
}

void controlsettings::setOverlayTransparency(int opacity)
{
    emit(overlayTransparency(qBound(0, opacity, 4)));
}

void controlsettings::editTouchLayout()
{
    emit startTouchLayoutEdit();
}

void controlsettings::resetTouchLayout()
{
    if (QMessageBox::question(this, tr("Reset Touch Buttons"),
            tr("Restore all touchscreen button positions and sizes to default?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        QSettings settings;
        for (int i = 0; i < 8; ++i)
            settings.remove(QString("gpsp_touch_size_v1_%1").arg(i));
        settings.sync();
        emit resetTouchLayoutRequested();
    }
}
