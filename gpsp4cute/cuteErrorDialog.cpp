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


#include "cuteErrorDialog.h"
#include "cuteDebug.h"

cuteErrorDialog::cuteErrorDialog( QString message, QWidget *parent)
    : QDialog(parent)
{
	ui.setupUi(this);
	ui.errorLabel->setText( message );
	connect(ui.OkButton, SIGNAL(clicked()), this, SLOT(buttonClicked()));
	
}

cuteErrorDialog::~cuteErrorDialog()
{

}

void cuteErrorDialog::keyPressEvent( QKeyEvent* event )
{
    switch( event->key() )
        {
        case Qt::Key_Select:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
        case Qt::Key_Escape:
        case Qt::Key_Back:
            if( !event->isAutoRepeat() )
                buttonClicked();
            event->accept();
            break;
        default:
            QDialog::keyPressEvent( event );
            break;
        }
}

void cuteErrorDialog::buttonClicked()
{
	__DEBUG_IN
	emit( notifiedUser() );
}
