/* gpsp4cute
 *
 * Copyright (C) 2010 Summeli <summeli@summeli.fi>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */


#ifndef GPSP4QT_H
#define GPSP4QT_H

#include <QtGui/QMainWindow>
#include <QKeyEvent>
#include <QShowEvent>
#include <QHideEvent>
#include <QRect>
#include <QList>
#include <QThread>
#include <QImage>
// these used to arrive indirectly through the (removed) QtOpenGL include
#include <QWidget>
#include <QPixmap>
#include <QPainter>
#include <QPoint>
#include <QColor>
#include <QEvent>
#include <QTouchEvent>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>

#include "dpadwidget.h" 
#include "gpspSettings.h"
#include "MEmulatorAdaptation.h"
#include "QRemoteControlKeys.h"
#include "cuteErrorDialog.h"
#include "AntAudio.h"
#include "dpadwidget.h"
#include "rightbuttonwidget.h"

class gpspadaptation;

/* This class is the UI controller in the UI thread side
 * it's only purpose is to keep things in order in the UI
 * thread side */
class gpsp4Qt : public QWidget, MEmulatorAdaptation
{
    Q_OBJECT

public:
    gpsp4Qt(QWidget *parent = 0);
    ~gpsp4Qt();

public:
    void setRemoteControl( QRemoteControlKeys* remote );
    void keyPressEvent( QKeyEvent * event);
    void keyReleaseEvent(QKeyEvent* event);
    bool event(QEvent *event);

//rendering stuff
public slots:
    void render();

protected:
    void paintEvent(QPaintEvent *);
    void showEvent(QShowEvent *);
    void hideEvent(QHideEvent *);

public: //From MEmulatorAdaptation
    quint32 getGpspKeys();

public:
    void LoadROM(QString rom, TGPSPSettings antSettings);
    void LoadState( int state );
    void SaveState( int state );
    void reset();
    void continueGame();
    
signals:
    void Start();
    void Stop();
    void doLoadROM(QString rom, TGPSPSettings antSettings);
    void showmenu();
    void saveState(int state);
    void loadState( int state);
    void resetgpsp();
    void exitgpsp();
    
    
public slots:
    void showAntSnesMenu();
    void updateSettings( TGPSPSettings );
    void beginTouchLayoutEdit();
    void resetTouchLayout();
    void showErrorNote( QString message );
    void errorNoteDismissed();
    		
private slots:
	void listencontrols();
    
private:
    QRect gameRect() const;
    quint32 hardKeyMask(QKeyEvent* event) const;
    bool isMenuKey(QKeyEvent* event) const;
    void LoadButtons();
    void ApplyTransparency(QPixmap &pm, QString png);

private:
    CAntAudio* m_audio;
    TGPSPSettings m_settings;
    QRemoteControlKeys* m_remotecontrol;
    DPadWidget* m_dpad;
    gpspadaptation* m_adaptation;
    QString m_currentROM;
    cuteErrorDialog* m_errorDialog;
    rightbuttonwidget* m_rightButtons;
    
    quint32 m_softKeys;
    quint32 m_hardKeys;

    //drawing
    QImage* m_buf;
    QImage m_filteredBuf;
    QImage m_xbrzSourceBuf;
    QImage m_fsrSourceBuf;
    QImage m_fsrEasuBuf;
    // Recompute the expensive xBRZ image on alternate emulated frames.
    int m_xbrzFrameSkipCounter;
    int m_fsrFrameSkipCounter;
    QPixmap m_dpadGraphics;
    QPixmap m_buttonsGraphics;
    QPixmap m_aGraphics;
    QPixmap m_bGraphics;
    QPixmap m_tlGraphics;
    QPixmap m_trGraphics;
    QPixmap m_menuGraphics;
    QPixmap m_startSelectGraphics;
    QPixmap m_startGraphics;
    QPixmap m_selectGraphics;
    int m_buttonOpacity;
    int m_stretch;
    int m_screenHeight;
    bool m_inMenu;
    int m_touchScale;
    int m_touchSizes[8];
    QPoint m_touchPositions[8];
    bool m_layoutEditMode;
    int m_dragTouchIndex;
    QPoint m_lastDragPoint;
    QRect touchItemRect(int index) const;
    void saveTouchLayout();
};

#endif // GPSP4QT_H
