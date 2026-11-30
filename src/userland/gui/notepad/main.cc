/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include <GClient/GClient.h>
#include <widget/window/gwindowwidget.h>
#include <widget/checkbox/gcheckbox.h>
#include <widget/radiobutton/gradiobutton.h>
#include <widget/radiobutton/gradiogroup.h>
#include <widget/layout/verticallayout.h>
#include <widget/layout/horizontallayout.h>
#include <widget/text/glineedit.h>
#include <widget/text/gtextbox.h>
#include <widget/text/grichedit.h>
#include <ClientObjects/LocalTimerService.h>
#include <ClientObjects/CDebug.h>              //Fase H — Debug::log demo
#include <basics/font.h>
#include <unistd.h>
#include <string.h>

static void onToggled(IWidget*) {}

static void onTitleEnter(GLineEdit* le) {
    const char* t = le->text();
    write(1, "titulo: ", 8);
    write(1, t, strlen(t));
    write(1, "\n", 1);
}

//Ptr al body para que los callbacks estaticos del toolbar puedan acceder.
//El toolkit no soporta lambdas con capture — se usa esta variable static
//de archivo. Alcance: una sola instancia de notepad por proceso.
static GRichEdit* g_body = 0;

static void onBoldToggled(IWidget* sender) {
    if (!g_body) return;
    GCheckBox* cb = static_cast<GCheckBox*>(sender);
    g_body->applyBoldToSelection(cb->checked());
}

static void onUnderlineToggled(IWidget* sender) {
    if (!g_body) return;
    GCheckBox* cb = static_cast<GCheckBox*>(sender);
    g_body->applyUnderlineToSelection(cb->checked());
}

int main(int argc, char* argv[]) {
    GClient client;
    //Fase H — activar bus de debug. Sin esto, Debug::log es no-op.
    Debug::attach(&client);
    Debug::log("notepad started argc=%d", argc);
    Debug::window("initializing widget tree");     //demo API por canal
    GWindowWidget window(50, 50, 340, 300);
    window.setTitle("Notepad");
    window.setIconPath("a/not.png");

    Gfont* font = new Gfont();

    // ── Fila de checkboxes ──────────────────────────────
    GWidget* chkRow = new GWidget(0, 0, 0, 0);
    HorizontalLayout* hbox = new HorizontalLayout(8);
    hbox->setVerticalAlign(laCenter);
    chkRow->setLayout(hbox);

    GCheckBox* chkNegrita   = new GCheckBox(0, 0, 0, 0, "Negrita");
    GCheckBox* chkCursiva   = new GCheckBox(0, 0, 0, 0, "Cursiva");
    GCheckBox* chkSubrayado = new GCheckBox(0, 0, 0, 0, "Subrayado");

    chkNegrita->setFont(font);   chkNegrita->setChecked(true);
    chkCursiva->setFont(font);   chkCursiva->setChecked(true);
    chkSubrayado->setFont(font);

    //Negrita/Subrayado se cablean cuando `body` este creado (mas abajo).
    //Cursiva queda no-op — italic no esta en el MVP de GRichEdit.
    chkCursiva->toggled = onToggled;

    chkRow->addChild(chkNegrita);
    chkRow->addChild(chkCursiva);
    chkRow->addChild(chkSubrayado);

    // ── Panel de radio buttons ──────────────────────────
    GWidget* rdoPanel = new GWidget(0, 0, 0, 0);
    rdoPanel->setLayout(new VerticalLayout(4));

    GRadioGroup*  formatGroup = new GRadioGroup();
    GRadioButton* rdoPlain    = new GRadioButton(0, 0, 0, 0, "Texto plano");
    GRadioButton* rdoRTF      = new GRadioButton(0, 0, 0, 0, "RTF");
    GRadioButton* rdoMarkdown = new GRadioButton(0, 0, 0, 0, "Markdown");

    rdoPlain->setFont(font);    rdoPlain->setGroup(formatGroup);
    rdoRTF->setFont(font);      rdoRTF->setGroup(formatGroup);
    rdoMarkdown->setFont(font); rdoMarkdown->setGroup(formatGroup);

    rdoPlain->toggled = rdoRTF->toggled = rdoMarkdown->toggled = onToggled;

    formatGroup->select(rdoPlain);

    rdoPanel->addChild(rdoPlain);
    rdoPanel->addChild(rdoRTF);
    rdoPanel->addChild(rdoMarkdown);

    // ── GLineEdit — titulo del documento ────────────────
    //Timer service local para el cursor blink (500ms). Se pasa al widget;
    //ownership queda en main (stack) — el widget solo guarda el puntero.
    LocalTimerService timerSvc(client.runtime());
    GLineEdit* titleInput = new GLineEdit(0, 0, 0, 24);
    titleInput->setFont(font);
    titleInput->setPlaceholder("titulo del documento");
    titleInput->setTimerService(&timerSvc);
    titleInput->onEnter = onTitleEnter;

    // ── GRichEdit — cuerpo del documento con formato ────
    GRichEdit* body = new GRichEdit(0, 0, 0, 0);
    body->setFont(font);
    body->setPlaceholder("escribe aqui...");
    body->setTimerService(&timerSvc);
    body->setStretchFactor(1);
    g_body = body;

    //Wire de los checkboxes al selection actual del body.
    chkNegrita->toggled   = onBoldToggled;
    chkSubrayado->toggled = onUnderlineToggled;

    // ── Ventana ─────────────────────────────────────────
    window.setLayout(new VerticalLayout(6));
    window.addChild(chkRow);
    window.addChild(rdoPanel);
    window.addChild(titleInput);
    window.addChild(body);

    window.attach(&client);
    window.show();
    window.run();
    return 0;
}
