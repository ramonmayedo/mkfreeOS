#ifndef TREENODE_H
#define TREENODE_H
#include "../../basics/list.h"
#include "../../basics/cstring.h"

class GgraphicsBitmap;

class TreeNode {
public:
    TreeNode(const char* atext, TreeNode* aparent = 0);
    //Borra hijos recursivamente — el árbol es dueño de sus nodos.
    ~TreeNode();

    TreeNode* addChild(const char* text);
    //Desvincula el nodo del padre sin borrarlo — el caller se hace cargo.
    void      removeChild(TreeNode* child);

    string           text;
    TreeNode*        parent;
    Clist<TreeNode*> children;
    bool             expanded;
    bool             childrenLoaded;  //false = lazy: app rellena hijos al expandir
    GgraphicsBitmap* icon;            //no owned; null = sin icono
    void*            userData;        //no owned; la app gestiona el ciclo de vida
};

#endif
