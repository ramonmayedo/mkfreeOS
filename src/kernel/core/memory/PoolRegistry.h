#ifndef POOLREGISTRY_H
#define POOLREGISTRY_H

class MemoryPool;

class PoolRegistry {
public:
    static const int MAX_POOLS = 16;

    bool add(MemoryPool* pool) {
        if (count >= MAX_POOLS) return false;
        pools[count++] = pool;
        return true;
    }

    MemoryPool* get(int index) {
        if (index >= count) return nullptr;
        return pools[index];
    }

    int size() const { return count; }

private:
    MemoryPool* pools[MAX_POOLS];
    int          count = 0;
};

#endif
