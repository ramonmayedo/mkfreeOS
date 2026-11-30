#include "treenode.h"

TreeNode::TreeNode(const char* atext, TreeNode* aparent)
    : text(atext ? atext : ""),
      parent(aparent),
      expanded(false),
      childrenLoaded(true),
      icon(0),
      userData(0) {}

TreeNode::~TreeNode() {
    for (int i = 0; i < children.count(); i++)
        delete children.getItem(i);
    children.clear();
}

TreeNode* TreeNode::addChild(const char* atext) {
    TreeNode* node = new TreeNode(atext, this);
    children.add(node);
    return node;
}

void TreeNode::removeChild(TreeNode* child) {
    children.remove(child);
    child->parent = 0;
}
