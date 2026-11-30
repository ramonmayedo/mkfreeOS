# libgui — toolkit GUI del cliente (basics + widget + client + resources).
# Archive `libgui.lib` que linkean windowserver + apps GUI.

add_library(libgui STATIC
    basics/iconfont.cpp
    basics/gicon.cpp
    basics/canvasPainter.cpp
    basics/textlayout.cpp
    basics/damageregion.cpp
    basics/gpoint.cpp
    basics/gsize.cpp
    basics/cstring.cpp
    basics/grect.cpp
    basics/gcolor.cpp
    basics/object.cpp
    basics/gbitmap.cpp
    basics/bufferedsurface.cpp
    basics/font.cpp
    basics/vstring.cpp
    basics/slines.cpp
    basics/columns.cpp
    basics/png.cpp
    basics/puff.cpp

    widget/core/gwidget.cpp
    widget/core/gcontrol.cpp
    widget/core/focusmanager.cpp
    widget/core/theme.cpp
    widget/window/widgetroot.cpp
    widget/window/cwindowhost.cpp
    widget/window/gwindowwidget.cpp
    widget/image/gimage.cpp
    widget/image/imagerenderer.cpp
    widget/label/glabel.cpp
    widget/label/labelrenderer.cpp
    widget/button/gbutton.cpp
    widget/button/buttonrenderer.cpp
    widget/checkbox/gcheckbox.cpp
    widget/checkbox/checkboxrenderer.cpp
    widget/radiobutton/gradiobutton.cpp
    widget/radiobutton/gradiogroup.cpp
    widget/radiobutton/radiobuttonrenderer.cpp
    widget/panel/gpanel.cpp
    widget/scrollbar/gscrollbar.cpp
    widget/scrollbar/scrollbarrenderer.cpp
    widget/scrollview/gscrollview.cpp
    widget/text/gtexteditor.cpp
    widget/text/glineedit.cpp
    widget/text/gtextbox.cpp
    widget/text/grichedit.cpp
    widget/layout/absolutelayout.cpp
    widget/layout/verticallayout.cpp
    widget/layout/horizontallayout.cpp
    widget/treeview/treenode.cpp
    widget/treeview/gtreeview.cpp
    widget/treeview/treeviewrenderer.cpp
    widget/listview/ilistmodel.cpp
    widget/listview/listlayout.cpp
    widget/listview/iconlayout.cpp
    widget/listview/glistview.cpp
    widget/listview/listviewrenderer.cpp
    widget/listview/filesystemmodel.cpp
    widget/listview/gcolumn.cpp
    widget/listview/gheaderview.cpp

    resources/icons.cpp
)

target_link_libraries(libgui PUBLIC userspace_flags libc libipc mkfree_transport)

# libgui expone su root como PUBLIC include — muchos .cpp internos usan
# "../basics/..." relativo; los callers (windowserver, apps) tambien
# necesitan tener basics/ + widget/ + client/ visibles.
#
# Ademas expone windowing/core/server/ y windowing/core/client/ para que
# widget/* compile — widget/window/cwindowhost.cpp usa <CClient/CClient.h>
# y <ClientObjects/CWindow.h>, widget/text/gtexteditor.cpp usa
# <ClientObjects/LocalTimerService.h>, y todo widget usa <Services/WindowServer.h>
# (eCommandServer enum).
# Solo include paths — no link deps (mkfree_windowserver_core y mkfree_windowclient
# ambos dependen de libgui, un link dep aca cerraria un ciclo). Los .obj de widget
# quedan con referencias sin resolver a CClient::* — se resuelven al linkear
# la app, que agrega mkfree_windowclient.
target_include_directories(libgui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/basics
    ${CMAKE_SOURCE_DIR}/windowing/core/server
    ${CMAKE_SOURCE_DIR}/windowing/core/client
)

set_target_properties(libgui PROPERTIES
    OUTPUT_NAME "libgui"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
