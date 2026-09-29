#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <mutex>
#include <queue>
#include <unordered_map>

namespace ais
{
namespace imgkit
{

/**
 * @brief 按 int id 存放堆对象的全局表。
 *
 * 表操作（NewItem / GetItem / DeleteItem）有锁。GetItem 返回的指针在锁外使用，
 * 生命周期由调用方保证：跨线程、交给 GPU、DeleteItem 之后还要用，必须先深拷。
 */
template<class T>
class MemoryManager
{
public:
    static MemoryManager& Instance()
    {
        static MemoryManager instance;
        return instance;
    }

    MemoryManager(const MemoryManager&) = delete;
    MemoryManager& operator=(const MemoryManager&) = delete;

    template<typename... Args>
    T* NewItem(int& index, Args... args)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_eraseQueue.empty()) {
            index = m_eraseQueue.front();
            m_eraseQueue.pop();
        } else {
            index = m_index;
            ++m_index;
        }
        m_map.emplace(index, new T(args...));
        return m_map[index];
    }

    bool DeleteItem(int index)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_map.find(index);
        if (it == m_map.end()) {
            return false;
        }
        delete it->second;
        m_map.erase(it);
        m_eraseQueue.emplace(index);
        return true;
    }

    T* GetItem(int index)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_map.find(index);
        if (it == m_map.end()) {
            return nullptr;
        }
        return it->second;
    }

private:
    MemoryManager() : m_index(1) {}

    ~MemoryManager()
    {
        for (auto& item : m_map) {
            delete item.second;
        }
    }

    std::unordered_map<int, T*> m_map;
    int m_index;
    std::mutex m_mutex;
    std::queue<int> m_eraseQueue;
};

} // namespace imgkit
} // namespace ais

#endif // MEMORY_MANAGER_H
