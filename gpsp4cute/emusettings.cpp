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

#include <QFileDialog>
#include <QString>
#include <QSettings>
#include <QDir>
#include <QApplication>
#include <QKeyEvent>
#include <QAbstractButton>
#include <QComboBox>
#include <QSlider>
#include <QAbstractScrollArea>
#include <QMetaObject>

#include "emusettings.h"
#include "cuteDebug.h"

#define KSettingsVersion 11

EmuSettings::EmuSettings(QWidget *parent)
    : QMainWindow(parent)
{
	// never leave these uninitialised, the key navigation checks them
	keydialog = NULL;
	about = NULL;
	errorDialog = NULL;
	remotecontrol = NULL;
	currentWidget = EMainWidget;

	loadSettings();
	
	ui.setupUi(this);
	showFullScreen();
	
	saveSlotIndexChanged(gpspsettings.iLastSlot);
	//int audioOn, int samplerte, int stereoOn, int volume, bool enablespeedhack, QWidget *parent 
	//TODO: read settings
	audiosettings = new AudioSettings(gpspsettings.iAudioOn, gpspsettings.iVolume, this );
	audiosettings->setGeometry(QRect(0, 0, 640, 150));
	audiosettings->hide();
	
        antvideosettings =new videosettings( gpspsettings.iShowFPS,
                                            gpspsettings.iStretch,
                                            gpspsettings.iFramebufferScale,
                                            gpspsettings.iImageFilter,
                                            gpspsettings.iDisplayMode, this );
	antvideosettings->setGeometry(QRect(0, 0, 640, 230));
	antvideosettings->hide();
	
	fileview = new filewidget( gpspsettings.iLastROM, gpspsettings.iBios,
			this );
	fileview->setGeometry(QRect(0, 0, 640, 150));
	fileview->hide();
		
        keysettings =new controlsettings( gpspsettings.iDpadSettings, gpspsettings.iButtonSettings, gpspsettings.iTouchScale, gpspsettings.iButtonOpacity, this );
	// Keep the controls settings panel just above the Save/Load State area.
	keysettings->setGeometry(QRect(0, 5, 640, 245));
	keysettings->hide();
	
	currentWidget = EMainWidget;
	
	ui.saveSlotBox->setCurrentIndex(gpspsettings.iLastSlot);
	
	//connect buttons
	connect(ui.fileButton, SIGNAL(clicked()), this, SLOT(showFileMenu()));
	connect(ui.audioButton, SIGNAL(clicked()), this, SLOT(showAudioSettings()));
	connect(ui.videoButton, SIGNAL(clicked()), this, SLOT(showVideoSettings()));
	connect(ui.controlsButton, SIGNAL(clicked()), this, SLOT(showControlSettings()));
	connect(ui.exitButton, SIGNAL(clicked()), this, SLOT(exit()));
	connect(ui.loadStateButton, SIGNAL(clicked()), this, SLOT(loadStateButtonClicked()));
	connect(ui.saveStateButton, SIGNAL(clicked()), this, SLOT(saveStateButtonClicked()));
	connect(ui.resetButton, SIGNAL(clicked()), this, SLOT(resetButtonClicked()));
	connect(ui.ContinueButton, SIGNAL(clicked()), this, SLOT(continueClicked()));
	connect(ui.aboutButton, SIGNAL(clicked()), this, SLOT(aboutClicked()));
	connect(ui.saveSlotBox, SIGNAL(currentIndexChanged(int)), this, SLOT(saveSlotIndexChanged(int)));
	
	//connect audio settins
	connect( audiosettings, SIGNAL(AudioOn(int)), this, SLOT( setAudioOn(int)));
	connect( audiosettings, SIGNAL(Volume(int)), this, SLOT( setVolume(int)));
	
	//connect video settings
	connect( antvideosettings, SIGNAL(showFPS(bool)), this, SLOT( showFPS(bool) ));
        connect( antvideosettings, SIGNAL(stretch(int)), this, SLOT( stretch(int) ));
        connect( antvideosettings, SIGNAL(framebufferScale(int)), this, SLOT(framebufferScale(int)));
        connect( antvideosettings, SIGNAL(imageFilter(int)), this, SLOT(imageFilter(int)));
        connect( antvideosettings, SIGNAL(displayMode(int)), this, SLOT(displayMode(int)));

	//connect filewidget
	connect( fileview, SIGNAL(loadROM()), this, SLOT( loadROM()));
	connect( fileview, SIGNAL(setBios()), this, SLOT( setBios()));
	
	//connect control settings
	connect( keysettings, SIGNAL(runkeyconfig()), this, SLOT( keyConfig() ));
        connect( keysettings, SIGNAL(dpadSettings(int)), this, SLOT( DPadSettings(int) ));
        connect( keysettings, SIGNAL(buttonSettings(int)), this, SLOT( ButtonSettings(int) ));
        connect( keysettings, SIGNAL(touchScale(int)), this, SLOT( TouchScale(int) ));
        connect( keysettings, SIGNAL(buttonOpacity(int)), this, SLOT(buttonOpacity(int)));
        connect( keysettings, SIGNAL(startTouchLayoutEdit()), this, SLOT(startTouchLayoutEdit()));
        connect( keysettings, SIGNAL(resetTouchLayoutRequested()), this, SIGNAL(resetTouchLayoutRequested()));

	romloaded = false;
	settingsChanged = false;
	errorDialog = NULL;

	// physical keyboard navigation (Nokia E6 and other QWERTY / D-pad phones)
	qApp->installEventFilter(this);
	focusDefault();
}

EmuSettings::~EmuSettings()
{
	savecurrentSettings();
	
	//delete all views
	delete keysettings;
	delete antvideosettings;
	delete audiosettings;
	delete fileview;
}

void EmuSettings::setRemoteControl( QRemoteControlKeys* remote )
	{
	remotecontrol = remote;
	}
void EmuSettings::loadROM()
    {    
    __DEBUG_IN
    QDir dir(gpspsettings.iLastROM);
    QString rom = QFileDialog::getOpenFileName(this,
                    tr("Open File"),
                    dir.absolutePath(),
                    tr("ROMs (*.GBA *.gba *.zip *.ZIP);;"));
    if( rom.isEmpty() )
        {
		return;
        }
    
    gpspsettings.iLastROM = rom;
    savecurrentSettings();
    fileview->setRomLabel( rom );
    emit( LoadROM( rom,gpspsettings ));
    romloaded = true;
    __DEBUG_OUT
    }

void EmuSettings::setBios()
    {
    savecurrentSettings();
    QDir dir(gpspsettings.iBios);
    QString bios = QFileDialog::getOpenFileName(this,
                    tr("Bios"),
                    dir.absolutePath(),
                    tr("ROMs (*.bin *.BIN);;"));
    if( bios.isEmpty() )
        {
		return;
        }
    
    fileview->setBiosLabel( bios );
    gpspsettings.iBios = bios;
    
    //check that bios is valid
    if( !isBiosValid( bios.toStdString().c_str() ) )
    	{
        //dispatch error note
        QString error;
        error.append("You have an incorrect BIOS image.                 \n");
        error.append("While many games will work fine, some will not. It\n");
        error.append("is strongly recommended that you obtain the       \n");
        error.append("correct BIOS file. Do NOT report any bugs if you  \n");
        error.append("are seeing this message.                          \n");
        errorDialog = new cuteErrorDialog( error, this );
        connect(errorDialog, SIGNAL(notifiedUser()), this, SLOT(errorNoteDismissed()) );
        errorDialog->show();
        errorDialog->setFocus();
    	}
    }

void EmuSettings::showFileMenu()
	{
	if( currentWidget == EFileWidget )
		{
		//hide file Widget, and continue
		fileview->hide();
		ui.settingsViewWidget->show();
		currentWidget = EMainWidget;
		}
	else
		{
		hidecurrentWidget();
		fileview->show();
		currentWidget = EFileWidget;
		}
	focusDefault();
	}

void EmuSettings::keyConfig()
    {
    keydialog = new keyconfigdialog( this );
    connect(keydialog, SIGNAL(configDone()), this, SLOT(keyconfigDone()));
    remotecontrol->subscribeKeyEvent( keydialog );
    keydialog->show();
    keydialog->setFocus();
    // the key config must see every key, including arrows and OK
    keydialog->grabKeyboard();
    }

void EmuSettings::DPadSettings( int settings )
    {
    __DEBUG_IN
    __DEBUG2("current screensetetings are", settings );
    settingsChanged = true;
    gpspsettings.iDpadSettings = settings;
    __DEBUG_OUT
    }

void EmuSettings::ButtonSettings( int settings )
{
    settingsChanged = true;
    gpspsettings.iButtonSettings = settings;
}

void EmuSettings::TouchScale( int scale )
{
    settingsChanged = true;
    gpspsettings.iTouchScale = scale;
}

void EmuSettings::startTouchLayoutEdit()
{
    savecurrentSettings();
    emit editTouchLayoutRequested();
}


void EmuSettings::showFPS( bool showFPS )
	{
	__DEBUG_IN
	settingsChanged = true;
	gpspsettings.iShowFPS = showFPS;
	__DEBUG_OUT
	}

void EmuSettings::stretch( int stretch )
{
    settingsChanged = true;
    gpspsettings.iStretch = stretch;
}

void EmuSettings::framebufferScale( int scale )
{
    settingsChanged = true;
    gpspsettings.iFramebufferScale = qBound(0, scale, 4);
}

void EmuSettings::imageFilter( int filter )
{
    settingsChanged = true;
    gpspsettings.iImageFilter = qBound(0, filter, 10);
}

void EmuSettings::displayMode( int mode )
{
    settingsChanged = true;
    gpspsettings.iDisplayMode = qBound(0, mode, 2);
}

void EmuSettings::buttonOpacity( int opacity )
{
    settingsChanged = true;
    gpspsettings.iButtonOpacity = opacity;
}

void EmuSettings::showAudioSettings()
	{
	if( currentWidget == EAudioWidget )
		{
		//hide audio Widget, and continue
		audiosettings->hide();
		ui.settingsViewWidget->show();
		currentWidget = EMainWidget;
		}
	else
		{
		hidecurrentWidget();
		audiosettings->show();
		currentWidget = EAudioWidget;
		}
	focusDefault();
	}

void EmuSettings::showVideoSettings()
	{
	if( currentWidget == EVideoWidget )
		{
		//hide video Widget, and continue
		antvideosettings->hide();
		ui.settingsViewWidget->show();
		currentWidget = EMainWidget;
		}
	else
		{
		hidecurrentWidget();
		antvideosettings->show();
		currentWidget = EVideoWidget;
		}
	
	focusDefault();
	}

void EmuSettings::showControlSettings()
	{
	if( currentWidget == EKeyWidget )
		{
		//hide keysettings Widget, and continue
		keysettings->hide();
		ui.settingsViewWidget->show();
		currentWidget = EMainWidget;
		}
	else
		{
		hidecurrentWidget();
		keysettings->show();
		currentWidget = EKeyWidget;
		}
	focusDefault();
	}

void EmuSettings::setAudioOn( int audioOn )
    {
	settingsChanged = true;
    gpspsettings.iAudioOn = (bool) audioOn;
    }

void EmuSettings::setVolume( int volume )
    {
	settingsChanged = true;
	gpspsettings.iVolume = volume;
    }

void EmuSettings::keyconfigDone()
    {
	settingsChanged = true;
	//get the key config
	for( int i=0; i<10; i++)
		{
		__DEBUG2("keyconfigDone: keyID is ", keydialog->getKeyBind(i) );
		gpspsettings.iScanKeyTable[i] = keydialog->getKeyBind(i);
		}
	//take the keyevents away, so it doesn't crash
	remotecontrol->subscribeKeyEvent( this );
    //Delete the dialog
	keydialog->releaseKeyboard();
	keydialog->hide();
    delete keydialog;
    keydialog = NULL;
    focusDefault();
    }

void EmuSettings::exit()
	{
	savecurrentSettings();
	QApplication::exit(0);
	}

void EmuSettings::resetButtonClicked()
	{
    if( settingsChanged )
    	{
		savecurrentSettings();
		emit( updateSettings(gpspsettings) );
		settingsChanged = false;
    	}
    
	if( romloaded )
		emit( resetGame() );
	}

void EmuSettings::continueClicked()
	{
    if( settingsChanged )
    	{
		savecurrentSettings();
		emit( updateSettings(gpspsettings) );
		settingsChanged = false;
    	}
    
	//if there was no ROM loaded, load previous ROM
	if( !romloaded )
		{
                //sanitycheck that we actually have a ROM to load
                if(  gpspsettings.iLastROM.length() < 3 )
                    return;
		emit( LoadROM( gpspsettings.iLastROM, gpspsettings ));
                romloaded = true;
		}
	//just continue the game
	else
		{
		emit( continueGame() );
		}
	}

void EmuSettings::aboutClicked()
	{
	__DEBUG_IN
	//show about dialog
	about = new aboutdialog( this ); 
	connect( about, SIGNAL(closeDialog()), this, SLOT( closeAboutDialog() ));
	about->show();
	about->setFocus();
	applyFocusPolicy( about );
	QAbstractButton* closeBtn = about->findChild<QAbstractButton*>();
	if( closeBtn )
		closeBtn->setFocus( Qt::OtherFocusReason );
	__DEBUG_OUT
	}

void EmuSettings::closeAboutDialog()
	{
	__DEBUG_IN
	disconnect( about, SIGNAL(closeDialog()), this, SLOT( closeAboutDialog() ));
	delete about;
	about = NULL;
	focusDefault();
	__DEBUG_OUT
	}

void EmuSettings::errorNoteDismissed()
	{
	__DEBUG_IN
	disconnect(errorDialog, SIGNAL(notifiedUser()), this, SLOT(errorNoteDismissed()) );
	delete errorDialog;
	errorDialog = NULL;
	__DEBUG_OUT
	}

void EmuSettings::saveSlotIndexChanged( int index )
	{
	__DEBUG_IN
	//change the pixmap
	/*
	QPixmap *pixmap = new QPixmap();
	QString filename = antsettings.iLastROM.left( antsettings.iLastROM.size() - 4 );
	filename.append( QString::number(index) );
	filename.append( ".jpg");
	
	bool loaded = pixmap->load(filename);
	if( loaded )
		{
		ui.stateLabel->setPixmap(*pixmap);
		ui.stateLabel->setScaledContents(true);
		}
	*/
	__DEBUG_OUT
	}

void EmuSettings::loadStateButtonClicked()
	{
	__DEBUG_IN
	gpspsettings.iLastSlot = ui.saveSlotBox->currentIndex();
	savecurrentSettings();
    if( settingsChanged )
    	{
		emit( updateSettings(gpspsettings) );
		settingsChanged = false;
    	}
	int state = ui.saveSlotBox->currentIndex();

    // A save state cannot be restored until the emulator core has loaded
    // its ROM and BIOS. On a fresh application launch, initialize the last
    // selected game first; queue LoadState immediately afterward so the
    // adaptation thread starts with valid ROM/BIOS paths.
    if( !romloaded )
        {
        if( gpspsettings.iLastROM.length() < 3 )
            return;
        emit( LoadROM( gpspsettings.iLastROM, gpspsettings ) );
        romloaded = true;
        }

	emit( LoadState(state) );
	__DEBUG_OUT
	}

void EmuSettings::saveStateButtonClicked()
	{
	__DEBUG_IN
	gpspsettings.iLastSlot = ui.saveSlotBox->currentIndex();
	savecurrentSettings();
	if( settingsChanged )
	   	{
		emit( updateSettings(gpspsettings) );
		settingsChanged = false;
	    }
	   
	int state = ui.saveSlotBox->currentIndex();
	emit( SaveState(state) );

	__DEBUG_OUT
	}

void EmuSettings::hidecurrentWidget()
	{
	switch( currentWidget )
		{
		case EMainWidget:
			ui.settingsViewWidget->hide();
			break;
		case EAudioWidget:
			audiosettings->hide();
			break;
		case EVideoWidget:
			antvideosettings->hide();
			break;
		case EKeyWidget:
			keysettings->hide();
			break;
		case EFileWidget:
			fileview->hide();
			break;
		}
	}

void EmuSettings::setDefaultSettings()
	{
	__DEBUG_IN
	gpspsettings.iVersion = KSettingsVersion;

	for(int i=0;i<10;i++)
		{
		gpspsettings.iScanKeyTable[i] = 0;
		}
	
	gpspsettings.iLastROM = "";
	gpspsettings.iBios = "";
	gpspsettings.iLastSlot = 0;
	gpspsettings.iShowFPS = false;
	gpspsettings.iAudioOn = false;
	gpspsettings.iVolume = 4;
	gpspsettings.iLastSlot = 1;
        gpspsettings.iDpadSettings = 0;
        gpspsettings.iStretch = 0; // 3:2
        gpspsettings.iFramebufferScale = 2; // 2x default
        gpspsettings.iImageFilter = 0; // None
        gpspsettings.iDisplayMode = 0; // CPU renderer remains the default
        gpspsettings.iButtonOpacity = 4;
        gpspsettings.iButtonSettings = 0;
        gpspsettings.iTouchScale = 100;
	__DEBUG_OUT
	}

void EmuSettings::savecurrentSettings()
	{
	__DEBUG_IN

	QSettings settings;
	settings.setValue("gpsp_version", KSettingsVersion );

	for(int i=0;i<10;i++)
		{
	    QString keyval = "gpsp_kebind";
	    keyval.append( QString::number(i) );
		settings.setValue(keyval, gpspsettings.iScanKeyTable[i]);
		}
	settings.setValue("gpsp_lastrom",gpspsettings.iLastROM);
	settings.setValue("gpsp_bios",gpspsettings.iBios);
	settings.setValue("gpsp_lastslot",gpspsettings.iLastSlot);
	settings.setValue("gpsp_showfps",gpspsettings.iShowFPS);
	settings.setValue("gpsp_audioOn",gpspsettings.iAudioOn);
	settings.setValue("gpsp_volume",gpspsettings.iVolume);
	settings.setValue("gpsp_lastslot",gpspsettings.iLastSlot);
        settings.setValue("gpsp_dpadsettings", gpspsettings.iDpadSettings);
        settings.setValue("gpsp_ButtonOpacity", gpspsettings.iButtonOpacity);
        settings.setValue("gpsp_Stretch", gpspsettings.iStretch);
        settings.setValue("gpsp_FramebufferScale", gpspsettings.iFramebufferScale);
        settings.setValue("gpsp_ImageFilter", gpspsettings.iImageFilter);
        settings.setValue("gpsp_DisplayMode", gpspsettings.iDisplayMode);
        settings.setValue("gpsp_ButtonSettings", gpspsettings.iButtonSettings);
        settings.setValue("gpsp_TouchScale", gpspsettings.iTouchScale);
	settings.sync();
	__DEBUG_OUT
	}

void EmuSettings::loadSettings()
	{
	__DEBUG_IN
	QSettings settings;
	int version = settings.value("gpsp_version").toInt();
	if( version != KSettingsVersion )
		{
		__DEBUG1("No version was set, creating default settings");
		setDefaultSettings();
		savecurrentSettings();
		return;
		}
	gpspsettings.iVersion = version;

	for(int i=0;i<10;i++)
		{
	    QString keyval = "gpsp_kebind";
	    keyval.append( QString::number(i) );
	    gpspsettings.iScanKeyTable[i] = settings.value(keyval).toUInt();
		}
	gpspsettings.iLastROM = settings.value("gpsp_lastrom").toString();
	gpspsettings.iBios = settings.value("gpsp_bios").toString();
	gpspsettings.iShowFPS = settings.value("gpsp_showfps").toBool();
	gpspsettings.iAudioOn = settings.value("gpsp_audioOn").toBool();
	gpspsettings.iVolume = settings.value("gpsp_volume").toInt();
	gpspsettings.iLastSlot = settings.value("gpsp_lastslot").toInt();
        gpspsettings.iDpadSettings = settings.value("gpsp_dpadsettings").toInt();
        gpspsettings.iButtonOpacity = settings.value("gpsp_ButtonOpacity").toInt();
        gpspsettings.iStretch = qBound(0, settings.value("gpsp_Stretch", 0).toInt(), 2);
        gpspsettings.iFramebufferScale = qBound(0, settings.value("gpsp_FramebufferScale", 2).toInt(), 4);
        gpspsettings.iImageFilter = qBound(0, settings.value("gpsp_ImageFilter", 0).toInt(), 10);
        gpspsettings.iDisplayMode = qBound(0, settings.value("gpsp_DisplayMode", 0).toInt(), 2);
        gpspsettings.iButtonSettings = settings.value("gpsp_ButtonSettings").toInt();
        gpspsettings.iTouchScale = settings.value("gpsp_TouchScale", 100).toInt();
	__DEBUG_OUT
	}


// ---------------------------------------------------------------------------
// Physical key navigation
// ---------------------------------------------------------------------------

void EmuSettings::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);

    // The forms were drawn for 640x360. The Nokia E6 is 640x480 in landscape,
    // so center the content vertically instead of leaving an empty strip.
    int m = qMax(0, (height() - 360) / 2);
    setContentsMargins(0, m, 0, m);

    qApp->installEventFilter(this);
    activateWindow();
    focusDefault();
}

void EmuSettings::hideEvent(QHideEvent* event)
{
    QMainWindow::hideEvent(event);
    qApp->removeEventFilter(this);
}

// Buttons, combo boxes and sliders must be focusable or no key reaches them.
// (The S60 style may clear the focus policy of touch-only widgets.)
void EmuSettings::applyFocusPolicy(QWidget* root)
{
    if( root == NULL )
        return;
    QList<QWidget*> widgets = root->findChildren<QWidget*>();
    widgets.append( root );
    foreach( QWidget* w, widgets )
        {
        if( qobject_cast<QAbstractButton*>(w) || qobject_cast<QComboBox*>(w)
            || qobject_cast<QSlider*>(w) )
            {
            w->setFocusPolicy( Qt::StrongFocus );
            }
        }
}

QWidget* EmuSettings::currentViewRoot()
{
    switch( currentWidget )
        {
        case EAudioWidget: return audiosettings;
        case EVideoWidget: return antvideosettings;
        case EKeyWidget:   return keysettings;
        case EFileWidget:  return fileview;
        default:           return NULL;
        }
}

void EmuSettings::focusDefault()
{
    applyFocusPolicy( this );

    QWidget* target = NULL;
    QWidget* root = currentViewRoot();
    if( root != NULL )
        {
        // first control (top-left) of the open sub page
        int best = 0x7fffffff;
        QList<QWidget*> list = root->findChildren<QWidget*>();
        foreach( QWidget* w, list )
            {
            if( !w->isVisible() || !w->isEnabled() || !( w->focusPolicy() & Qt::TabFocus ) )
                continue;
            QPoint p = w->mapTo( root, QPoint( 0, 0 ) );
            int score = p.y() * 1000 + p.x();
            if( score < best )
                {
                best = score;
                target = w;
                }
            }
        }
    if( target == NULL )
        target = ui.ContinueButton;
    if( target != NULL && target->isVisible() )
        target->setFocus( Qt::OtherFocusReason );
}

// Nearest focusable widget in the pressed direction.
QWidget* EmuSettings::findNeighbour(QWidget* from, int key)
{
    QPoint a = from->mapToGlobal( from->rect().center() );
    QWidget* best = NULL;
    int bestScore = 0x7fffffff;

    QList<QWidget*> list = findChildren<QWidget*>();
    foreach( QWidget* w, list )
        {
        if( w == from || !w->isVisible() || !w->isEnabled()
            || !( w->focusPolicy() & Qt::TabFocus ) )
            continue;
        QPoint b = w->mapToGlobal( w->rect().center() );
        int dx = b.x() - a.x();
        int dy = b.y() - a.y();
        int primary = 0;
        int secondary = 0;
        switch( key )
            {
            case Qt::Key_Up:
                if( dy >= -2 ) continue;
                primary = -dy; secondary = qAbs( dx );
                break;
            case Qt::Key_Down:
                if( dy <= 2 ) continue;
                primary = dy; secondary = qAbs( dx );
                break;
            case Qt::Key_Left:
                if( dx >= -2 ) continue;
                primary = -dx; secondary = qAbs( dy );
                break;
            default: // Right
                if( dx <= 2 ) continue;
                primary = dx; secondary = qAbs( dy );
                break;
            }
        int score = primary + secondary * 3;
        if( score < bestScore )
            {
            bestScore = score;
            best = w;
            }
        }
    return best;
}

void EmuSettings::goBack()
{
    if( about != NULL && about->isVisible() )
        {
        closeAboutDialog();
        }
    else if( currentWidget == EFileWidget )
        showFileMenu();
    else if( currentWidget == EAudioWidget )
        showAudioSettings();
    else if( currentWidget == EVideoWidget )
        showVideoSettings();
    else if( currentWidget == EKeyWidget )
        showControlSettings();
    else if( romloaded )
        continueClicked();
}

bool EmuSettings::eventFilter(QObject* obj, QEvent* event)
{
    if( event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease )
        return QMainWindow::eventFilter( obj, event );

    // The key config page records raw keys, never touch them
    if( keydialog != NULL && keydialog->isVisible() )
        return false;

    QKeyEvent* ke = static_cast<QKeyEvent*>( event );
    const bool press = ( event->type() == QEvent::KeyPress );
    const int k = ke->key();
    QWidget* fw = QApplication::focusWidget();

    const bool isArrow = ( k == Qt::Key_Up || k == Qt::Key_Down
                           || k == Qt::Key_Left || k == Qt::Key_Right );
    const bool isSelect = ( k == Qt::Key_Select );
    const bool isEnter = ( k == Qt::Key_Return || k == Qt::Key_Enter );
    const bool isBack = ( k == Qt::Key_Escape || k == Qt::Key_Back
                          || k == Qt::Key_Context2 || k == Qt::Key_Backspace );

    // nothing focused in the menu: first arrow / OK press picks a control
    if( fw == NULL )
        {
        if( obj == this && isVisible() && ( isArrow || isSelect || isEnter ) )
            {
            if( press )
                focusDefault();
            return true;
            }
        return false;
        }

    // handle each key press once, at the focused widget
    if( obj != fw )
        return false;

    const bool inOurWindow = ( fw->window() == this );

    // OK / Enter: press the focused control
    if( isSelect || ( isEnter && inOurWindow ) )
        {
        QAbstractButton* button = qobject_cast<QAbstractButton*>( fw );
        QComboBox* combo = qobject_cast<QComboBox*>( fw );
        if( button == NULL && combo == NULL )
            {
            if( !isSelect )
                return false;
            // e.g. the file list in the ROM dialog: OK acts like Enter
            if( press && !ke->isAutoRepeat() )
                {
                QKeyEvent down( QEvent::KeyPress, Qt::Key_Return, ke->modifiers() );
                QKeyEvent up( QEvent::KeyRelease, Qt::Key_Return, ke->modifiers() );
                QApplication::sendEvent( fw, &down );
                QApplication::sendEvent( fw, &up );
                }
            return true;
            }
        if( press && !ke->isAutoRepeat() )
            {
            if( button != NULL )
                button->click();
            else
                combo->showPopup();
            }
        return true;
        }

    if( !inOurWindow )
        return false;   // file dialog, combo popup: they navigate themselves

    // Back / Esc
    if( isBack )
        {
        if( press && !ke->isAutoRepeat() )
            QMetaObject::invokeMethod( this, "goBack", Qt::QueuedConnection );
        return true;
        }

    if( isArrow )
        {
        // scrolling text (about page) and sliders keep their own arrows
        if( qobject_cast<QAbstractScrollArea*>( fw ) != NULL )
            return false;
        if( qobject_cast<QSlider*>( fw ) != NULL && ( k == Qt::Key_Left || k == Qt::Key_Right ) )
            return false;

        QComboBox* combo = qobject_cast<QComboBox*>( fw );
        if( combo != NULL && ( k == Qt::Key_Left || k == Qt::Key_Right ) )
            {
            if( press )
                {
                int i = combo->currentIndex() + ( k == Qt::Key_Right ? 1 : -1 );
                if( i >= 0 && i < combo->count() )
                    combo->setCurrentIndex( i );
                }
            return true;
            }

        if( press )
            {
            QWidget* next = findNeighbour( fw, k );
            if( next != NULL )
                next->setFocus( Qt::TabFocusReason );
            }
        return true;
        }

    return false;
}
