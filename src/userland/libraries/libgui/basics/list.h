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

#ifndef LIST_H
#define LIST_H

//Precondicion: Dato es un tipo puntero (o construible desde 0). getFirst/
//getLast/getItem/removeFirst/removeLast retornan 0 cuando la lista esta
//vacia o el indice esta fuera de rango — para tipos no puntero usar
//isEmty()/count() antes de asumir semantica de "null".
template<class Dato>
class Cnode {
private:
    Cnode *next, *prev;
    Dato data;
public:
    Cnode(Dato adata){ data = adata; next = 0; prev = 0; }
    void setData(Dato adata){ data = adata; }
    void setNext(Cnode *anext){ next = anext; }
    void setPrev(Cnode *aprev){ prev = aprev; }
    //Const: solo lee. Permite iteracion desde contextos const (layouts).
    Dato   getData() const { return data; }
    Cnode* getNext() const { return next; }
    Cnode* getPrev() const { return prev; }
};

template<class Dato>
class Clist {
private:
    Cnode<Dato> *firstNode;
    Cnode<Dato> *lastNode;
    int ncount;
protected:
    Cnode<Dato> *getNode(int aindex){
        Cnode<Dato> *item = firstNode;
        for (int i = 0; i < aindex; i++)
            item = item->getNext();
        return item;
    }
    //Overload const — usada por los readers const abajo.
    const Cnode<Dato> *getNode(int aindex) const {
        const Cnode<Dato> *item = firstNode;
        for (int i = 0; i < aindex; i++)
            item = item->getNext();
        return item;
    }
public:
    Clist(){ firstNode = 0; lastNode = 0; ncount = 0; }
    ~Clist(){ clear(); }

    void initialize(){ firstNode = 0; lastNode = 0; ncount = 0; }

    int add(Dato aitem){
        Cnode<Dato> *newNode = new Cnode<Dato>(aitem);
        if (ncount == 0) {
            firstNode = newNode;
            lastNode = newNode;
        } else {
            newNode->setPrev(lastNode);
            lastNode->setNext(newNode);
            lastNode = newNode;
        }
        ncount++;
        return ncount;
    }

    //Guard contra lista vacia: firstNode puede ser 0.
    Dato getFirst() const { return firstNode ? firstNode->getData() : 0; }

    //Guard contra lista vacia: lastNode puede ser 0.
    Dato getLast() const { return lastNode ? lastNode->getData() : 0; }

    //Acceso directo al nodo cabeza/cola para iteracion O(n) sin re-walk.
    //Usar junto a Cnode::getNext() / getPrev() / getData().
    Cnode<Dato>* headNode() const { return firstNode; }
    Cnode<Dato>* tailNode() const { return lastNode; }

    int count() const { return ncount; }

    //Bounds check: rechaza negativos y >= ncount.
    Dato getItem(int aindex) const {
        if (aindex < 0 || aindex >= ncount) return 0;
        return getNode(aindex)->getData();
    }

    //Bounds check: rechaza negativos y >= ncount.
    void setItem(int aindex, Dato aitem){
        if (aindex < 0 || aindex >= ncount) return;
        getNode(aindex)->setData(aitem);
    }

    bool isEmty() const { return ncount == 0; }

    void clear(){
        if (ncount == 0) return;
        Cnode<Dato> *item = firstNode, *auxItem;
        for (int i = 0; i < ncount; i++) {
            auxItem = item;
            item = item->getNext();
            delete(auxItem);
        }
        firstNode = 0;
        lastNode = 0;
        ncount = 0;
    }

    //Bounds check: rechaza negativos y >= ncount para ambos indices.
    void move(int aindex1, int aindex2){
        if (aindex1 == aindex2) return;
        if (aindex1 < 0 || aindex1 >= ncount) return;
        if (aindex2 < 0 || aindex2 >= ncount) return;
        Cnode<Dato> *item1 = getNode(aindex1), *item2 = getNode(aindex2);
        Dato auxData = item1->getData();
        item1->setData(item2->getData());
        item2->setData(auxData);
    }

    //Bounds check: rechaza negativos. Cuando ncount llega a 0, resetea
    //firstNode/lastNode — evita punteros dangling que causaban UAF en
    //getFirst/getLast/removeFirst si se llamaban tras vaciar la lista.
    void delet(int aindex){
        if (aindex < 0 || aindex >= ncount) return;
        Cnode<Dato> *item = getNode(aindex);
        if (ncount > 1) {
            if (aindex == 0) {
                firstNode = item->getNext();
                firstNode->setPrev(0);
            } else if (aindex == ncount - 1) {
                lastNode = item->getPrev();
                lastNode->setNext(0);
            } else {
                item->getPrev()->setNext(item->getNext());
                item->getNext()->setPrev(item->getPrev());
            }
        } else {
            //ncount == 1: lista queda vacia. Resetear anchors.
            firstNode = 0;
            lastNode = 0;
        }
        ncount--;
        delete(item);
    }

    //Bounds check: rechaza negativos.
    void insert(int aindex, Dato aitem){
        if (ncount == 0) {
            add(aitem);
            return;
        }
        if (aindex < 0 || aindex >= ncount) return;
        Cnode<Dato> *newNode = new Cnode<Dato>(aitem), *node = getNode(aindex);
        newNode->setNext(node);
        if (node->getPrev() != 0) {
            node->getPrev()->setNext(newNode);
            newNode->setPrev(node->getPrev());
        } else firstNode = newNode;
        node->setPrev(newNode);
        ncount++;
    }

    int indexOf(Dato aitem) const {
        const Cnode<Dato> *item = firstNode;
        for (int i = 0; i < ncount; i++) {
            if (item->getData() == aitem) return i;
            item = item->getNext();
        }
        return -1;
    }

    //No llamar delet(-1) cuando el item no esta — antes disparaba null deref
    //dentro de delet. Los callers ya interpretan `-1` como "no encontrado".
    int remove(Dato aitem){
        int index = indexOf(aitem);
        if (index >= 0) delet(index);
        return index;
    }

    //Capturar data ANTES de delet (que libera el Cnode). Antes leia el data
    //field de memoria liberada — funcionaba por accidente cuando el allocator
    //no sobrescribia inmediatamente.
    Dato removeFirst(){
        if (ncount == 0) return 0;
        Dato data = firstNode->getData();
        delet(0);
        return data;
    }

    //Antes retornaba `lastNode` castado a void* (un Cnode*, no el data). Fix:
    //capturar getData() antes de delet, simetrico a removeFirst.
    Dato removeLast(){
        if (ncount == 0) return 0;
        Dato data = lastNode->getData();
        delet(ncount - 1);
        return data;
    }
};

#endif
