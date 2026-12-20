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

#ifndef EMUSETTINGS_H
#define EMUSETTINGS_H

#include <QtGui/QMainWindow>
#include <QShowEvent>
#include <QHideEvent>
#include "ui_emusettings.h"
#include "keyconfigdialog.h"
#include "audiosettings.h"
#include "gpspSettings.h"

#include "QRemoteControlKeys.h"
#include "videosettings.h"
#include "controlsettings.h"
#include "aboutdialog.h"
#include "filewidget.h"
#include "gpspadaptation.h"
#include "cuteErrorDialog.h"

class EmuSettings : public QMainWindow
{
    Q_OBJECT

    enum
    {
    	EEmptyWidget = 0,
    	EMainWidget = 1,
    	EAudioWidget = 2,
    	EVideoWidget = 3,
    	EKeyWidget = 4,
    	EFileWidget = 5
    };
public:
    EmuSettings(QWidget *parent = 0);
    ~EmuSettings();

public:
    void setRemoteControl( QRemoteControlKeys* remote );
    
public slots:
    void loadROM();
    void setBios();
    void showFileMenu();
    void keyConfig();
    void DPadSettings( int settings );
    void ButtonSettings( int settings );
    void TouchScale( int scale );
    void startTouchLayoutEdit();
    void showFPS( bool showFPS );
    void stretch( int stretch );
    void framebufferScale( int scale );
    void imageFilter( int filter );
    void displayMode( int mode );
    void buttonOpacity( int opacity );
    void keyconfigDone();
    void exit();
    void resetButtonClicked();
    void continueClicked();
    void aboutClicked();
    void saveSlotIndexChanged( int index );
    
    //states
    void loadStateButtonClicked();
    void saveStateButtonClicked();
    
    //Audio Settings
    void showAudioSettings();
    void setAudioOn( int audioOn );
    void setVolume( int volume );
    
    //Video Settings
    void showVideoSettings();
    
    void showControlSettings();
    void closeAboutDialog();
    
    void errorNoteDismissed();
    //physical keys: go one level back (sub page -> main page -> game)
    void goBack();
signals:
    void LoadROM( QString rom, TGPSPSettings antSettings );
    void LoadState( int state );
    void SaveState( int state );
    void resetGame();
    void continueGame();
    void updateSettings( TGPSPSettings );
    void editTouchLayoutRequested();
    void resetTouchLayoutRequested();
    
protected:
    void showEvent(QShowEvent* event);
    void hideEvent(QHideEvent* event);
    //keypad navigation for the whole menu
    bool eventFilter(QObject* obj, QEvent* event);

private:
    void applyFocusPolicy(QWidget* root);
    QWidget* currentViewRoot();
    QWidget* findNeighbour(QWidget* from, int key);
    void focusDefault();
    void hidecurrentWidget();
    void setDefaultSettings();
    void savecurrentSettings();
    void loadSettings();
    
private:
    Ui::EmuSettingsClass ui;
    keyconfigdialog* keydialog;
    AudioSettings* audiosettings;
    videosettings* antvideosettings;
    controlsettings* keysettings;
    filewidget* fileview;
    aboutdialog* about;
    
    int currentWidget;
    bool romloaded;
 
    bool settingsChanged;
    TGPSPSettings gpspsettings;
    QRemoteControlKeys* remotecontrol;
    cuteErrorDialog* errorDialog;
};

#endif // EMUSETTINGS_H
