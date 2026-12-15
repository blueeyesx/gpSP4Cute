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
    ui.touchScaleValueLabel->setText(QString::number(touchScale) + "%");
    ui.buttonOpacity->setValue(buttonOpacity);
    setButtonOpacity(buttonOpacity);

    connect(ui.keyconfigButton, SIGNAL(clicked()), this, SLOT(keyConfig()));
    connect(ui.dpadSettings, SIGNAL(currentIndexChanged(int)), this, SLOT(setDPadSettings(int)));
    connect(ui.touchScale, SIGNAL(valueChanged(int)), this, SLOT(setTouchScale(int)));
    connect(ui.buttonOpacity, SIGNAL(valueChanged(int)), this, SLOT(setButtonOpacity(int)));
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
    ui.touchScaleValueLabel->setText(QString::number(scale) + "%");
    emit(touchScale(scale));
}

void controlsettings::setButtonOpacity(int opacity)
{
    const int value = qBound(0, opacity, 4);
    switch (value) {
    case 0: ui.buttonOpacityLabel->setText("0%"); break;
    case 1: ui.buttonOpacityLabel->setText("25%"); break;
    case 2: ui.buttonOpacityLabel->setText("50%"); break;
    case 3: ui.buttonOpacityLabel->setText("75%"); break;
    default: ui.buttonOpacityLabel->setText("100%"); break;
    }
    emit(buttonOpacity(value));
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
