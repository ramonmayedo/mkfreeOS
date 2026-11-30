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

#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <GClient/GClient.h>
#include <widget/window/gwindowwidget.h>
#include <widget/button/gbutton.h>
#include <widget/label/glabel.h>
#include <widget/scrollview/gscrollview.h>
#include <widget/treeview/gtreeview.h>
#include <widget/listview/glistview.h>
#include <widget/listview/filesystemmodel.h>
#include <widget/listview/gcolumn.h>
#include <widget/listview/gheaderview.h>
#include <widget/layout/verticallayout.h>
#include <widget/layout/horizontallayout.h>
#include <basics/font.h>

static GLabel*          gPathLabel  = 0;
static GListView*       gListView   = 0;
static FileSystemModel* gFsModel    = 0;
static GColumnModel*    gColModel   = 0;
static GHeaderView*     gHeaderView = 0;
static GWidget*         gRightPanel = 0;

//--- callbacks de sort -------------------------------------------------------

static void onColumnHeaderClick(GHeaderView*, GColumn* col) {
    if (!gColModel || !gFsModel || !gListView) return;
    bool asc = true;
    if (strcmp(gColModel->sortColumnId(), col->id.c_str()) == 0)
        asc = !gColModel->sortAscending();
    gColModel->setSortColumn(col->id.c_str(), asc);
    gFsModel->sort(col->id.c_str(), asc);
    gListView->refresh();
    if (gHeaderView) gHeaderView->invalidate();
}

//--- callbacks toolbar -------------------------------------------------------

static void onAtras    (IWidget*) {}
static void onAdelante (IWidget*) {}
static void onArriba   (IWidget*) {}
static void onInicio   (IWidget*) {}
static void onRefrescar(IWidget*) {}

static void onVistaLista(IWidget*) {
    if (gListView)   gListView->setViewMode(vmList);
    if (gHeaderView) gHeaderView->setVisible(false);
    if (gRightPanel) gRightPanel->doLayout();
}
static void onVistaIconos(IWidget*) {
    if (gListView)   gListView->setViewMode(vmIcons);
    if (gHeaderView) gHeaderView->setVisible(false);
    if (gRightPanel) gRightPanel->doLayout();
}
static void onVistaDetalles(IWidget*) {
    if (gListView)   gListView->setViewMode(vmDetails);
    if (gHeaderView) gHeaderView->setVisible(true);
    if (gRightPanel) gRightPanel->doLayout();
}
static void onVistaMosaicos(IWidget*) {
    if (gListView)   gListView->setViewMode(vmTiles);
    if (gHeaderView) gHeaderView->setVisible(false);
    if (gRightPanel) gRightPanel->doLayout();
}

//--- callbacks árbol ---------------------------------------------------------

static void onTreeSelectionChanged(IWidget* sender) {
    GTreeView* tv   = static_cast<GTreeView*>(sender);
    TreeNode*  node = tv->selectedNode();
    if (!node) return;

    const char* path = node->userData ? (const char*)node->userData : 0;

    if (gPathLabel)
        gPathLabel->setText(path ? path : node->text.c_str());

    if (path && gFsModel) {
        gFsModel->setPath(path);
        if (gListView) gListView->refresh();
    }
}

static void onPopulateNode(GTreeView* tv, TreeNode* node) {
    (void)tv;
    const char* path = node->userData ? (const char*)node->userData
                                      : node->text.c_str();
    DIR* dir = opendir(path);
    if (!dir) return;

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        const char* n = entry->d_name;
        if (n[0] == '.' && (n[1] == '\0' || (n[1] == '.' && n[2] == '\0')))
            continue;

        TreeNode* child = node->addChild(entry->d_name);

        if (entry->d_type == DT_DIR) {
            int plen = strlen(path), nlen = strlen(entry->d_name);
            char* childPath = (char*)malloc(plen + nlen + 2);
            strcpy(childPath, path);
            if (plen > 0 && childPath[plen - 1] != '/')
                strcat(childPath, "/");
            strcat(childPath, entry->d_name);
            child->userData       = childPath;
            child->childrenLoaded = false;
        }
    }
    closedir(dir);
}

//--- main --------------------------------------------------------------------

int main(int argc, char *argv[]) {
    GClient client;
    GWindowWidget window(30, 30, 700, 520);
    window.setTitle("File Explorer");
    window.setIconPath("a/cons.png");

    Gfont* font = new Gfont();

    //--- Modelo de datos del panel derecho -----------------------------------
    FileSystemModel* fsModel = new FileSystemModel();
    gFsModel = fsModel;

    //--- Modelo de columnas (vmDetails) --------------------------------------
    GColumnModel* colModel = new GColumnModel();
    colModel->addColumn("name", "Nombre",     280);
    colModel->addColumn("size", "Tamano",      90, talignTopRight);
    colModel->addColumn("date", "Modificado", 140);
    colModel->computeLayout();
    gColModel = colModel;

    //--- Barra de herramientas -----------------------------------------------
    GWidget* toolbar = new GWidget(0, 0, 0, 0);
    toolbar->setLayout(new HorizontalLayout(4));

    GButton* btnAtras     = new GButton(0, 0, 0, 0, "Atras");
    GButton* btnAdelante  = new GButton(0, 0, 0, 0, "Adelante");
    GButton* btnArriba    = new GButton(0, 0, 0, 0, "Arriba");
    GButton* btnInicio    = new GButton(0, 0, 0, 0, "Inicio");
    GButton* btnRefrescar = new GButton(0, 0, 0, 0, "Refrescar");

    btnAtras->setFont(font);     btnAtras->setEnabled(false);    btnAtras->clicked    = onAtras;
    btnAdelante->setFont(font);  btnAdelante->setEnabled(false); btnAdelante->clicked = onAdelante;
    btnArriba->setFont(font);    btnArriba->clicked    = onArriba;
    btnInicio->setFont(font);    btnInicio->clicked    = onInicio;
    btnRefrescar->setFont(font); btnRefrescar->clicked = onRefrescar;

    toolbar->addChild(btnAtras);
    toolbar->addChild(btnAdelante);
    toolbar->addChild(btnArriba);
    toolbar->addChild(btnInicio);
    toolbar->addChild(btnRefrescar);

    GButton* btnLista    = new GButton(0, 0, 0, 0, "Lista");
    GButton* btnIconos   = new GButton(0, 0, 0, 0, "Iconos");
    GButton* btnDetalles = new GButton(0, 0, 0, 0, "Detalles");
    GButton* btnMosaicos = new GButton(0, 0, 0, 0, "Mosaicos");

    btnLista->setFont(font);     btnLista->clicked    = onVistaLista;
    btnIconos->setFont(font);    btnIconos->clicked   = onVistaIconos;
    btnDetalles->setFont(font);  btnDetalles->clicked = onVistaDetalles;
    btnMosaicos->setFont(font);  btnMosaicos->clicked = onVistaMosaicos;

    toolbar->addChild(btnLista);
    toolbar->addChild(btnIconos);
    toolbar->addChild(btnDetalles);
    toolbar->addChild(btnMosaicos);

    //--- Barra de ruta -------------------------------------------------------
    GLabel* pathLabel = new GLabel(0, 0, 0, 0, "a/", font);
    pathLabel->setAlignment(talignTopLeft);
    gPathLabel = pathLabel;

    //--- Panel izquierdo: árbol de directorios (ancho fijo 185 px) ----------
    GTreeView* treeView = new GTreeView(0, 0, 185, 400);
    treeView->setFont(font);
    treeView->selectionChanged = onTreeSelectionChanged;
    treeView->onPopulateNode   = onPopulateNode;

    TreeNode* nRoot       = treeView->addRootItem("a/");
    nRoot->childrenLoaded = false;
    nRoot->userData       = (void*)"a/";

    GScrollView* leftSv = new GScrollView(0, 0, 185, 400);
    treeView->setScrollView(leftSv);
    leftSv->setContent(treeView);

    //--- Header de columnas (solo visible en vmDetails) ----------------------
    GHeaderView* hv = new GHeaderView(0, 0, 0, 0);
    hv->setFont(font);
    hv->setColumnModel(colModel);
    hv->columnClicked = onColumnHeaderClick;
    hv->setVisible(false);
    gHeaderView = hv;

    //--- Panel derecho: lista de contenido (elástico) -----------------------
    GListView* listView = new GListView(0, 0, 400, 400);
    listView->setFont(font);
    listView->setViewMode(vmList);
    listView->setModel(fsModel);
    listView->setColumnModel(colModel);
    gListView = listView;

    GScrollView* rightSv = new GScrollView(0, 0, 0, 0);
    rightSv->setStretchFactor(1);
    listView->setScrollView(rightSv);
    rightSv->setContent(listView);

    //--- Contenedor derecho: header + scrollview ----------------------------
    GWidget* rightPanel = new GWidget(0, 0, 0, 0);
    rightPanel->setStretchFactor(1);
    gRightPanel = rightPanel;
    rightPanel->setLayout(new VerticalLayout(0));
    rightPanel->addChild(hv);
    rightPanel->addChild(rightSv);

    //--- Panel dividido izquierda / derecha ----------------------------------
    GWidget* splitPanel = new GWidget(0, 0, 0, 0);
    splitPanel->setStretchFactor(1);
    splitPanel->setLayout(new HorizontalLayout(2));
    splitPanel->addChild(leftSv);
    splitPanel->addChild(rightPanel);

    //--- Layout principal de la ventana --------------------------------------
    window.setLayout(new VerticalLayout(4));
    window.addChild(toolbar);
    window.addChild(pathLabel);
    window.addChild(splitPanel);

    window.attach(&client);
    window.show();
    window.run();
    return 0;
}
