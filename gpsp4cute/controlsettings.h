/* gpsp4cute - Controls settings */
#ifndef CONTROLSETTINGS_H
#define CONTROLSETTINGS_H
#include <QtGui/QWidget>
#include <QtGui/QMessageBox>
#include "ui_controlsettings.h"

class controlsettings : public QWidget
{
    Q_OBJECT
public:
    controlsettings(int dpadSettings, int hiddenABButtons, int touchScale, int buttonOpacity, QWidget *parent = 0);
    ~controlsettings();
public slots:
    void keyConfig();
    void setDPadSettings(int settings);
    void setButtonSettings(int settings);
    void setTouchScale(int scale);
    void setOverlayTransparency(int opacity);
    void editTouchLayout();
    void resetTouchLayout();
signals:
    void runkeyconfig();
    void dpadSettings(int settings);
    void buttonSettings(int settings);
    void touchScale(int scale);
    void overlayTransparency(int opacity);
    void startTouchLayoutEdit();
    void resetTouchLayoutRequested();
private:
    Ui::controlsettingsClass ui;
};
#endif // CONTROLSETTINGS_H
