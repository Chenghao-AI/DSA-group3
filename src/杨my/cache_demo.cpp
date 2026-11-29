#include <cstddef>
#include <iostream>
#include <iterator>
#include <list>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

using Key = std::string;
using Value = std::string;

class Cache {
public:
    virtual ~Cache() = default;
    virtual void put(const Key& key, Value value) = 0;
    // nullopt 表示未命中；空字符串也可以是一个有效的缓存值。
    virtual std::optional<Value> get(const Key& key) = 0;
    virtual void erase(const Key& key) = 0;
};

class MapCache final : public Cache {
    std::unordered_map<Key, Value> values_;
public:
    void put(const Key& key, Value value) override {
        values_.insert_or_assign(key, std::move(value));
    }
    std::optional<Value> get(const Key& key) override {
        auto it = values_.find(key);
        if (it == values_.end()) return std::nullopt;
        return it->second;
    }
    void erase(const Key& key) override { values_.erase(key); }
};

class CacheDecorator : public Cache {
protected:
    // 内层既可以是存储对象，也可以是另一个装饰器；未重写的操作默认转发给它。
    std::unique_ptr<Cache> inner_;
public:
    explicit CacheDecorator(std::unique_ptr<Cache> inner)
        : inner_(std::move(inner)) {
        if (!inner_) throw std::invalid_argument("missing cache");
    }
    void put(const Key& key, Value value) override {
        inner_->put(key, std::move(value));
    }
    std::optional<Value> get(const Key& key) override { return inner_->get(key); }
    void erase(const Key& key) override { inner_->erase(key); }
};

class LruCache final : public CacheDecorator {
    std::size_t capacity_;
    std::list<Key> order_;  // 表头最久未使用，表尾最近使用。
    // 保存链表迭代器，命中时可以直接定位节点，无需遍历。
    std::unordered_map<Key, std::list<Key>::iterator> position_;
public:
    LruCache(std::unique_ptr<Cache> inner, std::size_t capacity)
        : CacheDecorator(std::move(inner)), capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("capacity must be positive");
    }
    void put(const Key& key, Value value) override {
        CacheDecorator::put(key, std::move(value));
        auto it = position_.find(key);
        if (it != position_.end()) {
            // 覆盖已有键也算一次访问。splice 移动原节点，索引中的迭代器仍然有效。
            order_.splice(order_.end(), order_, it->second);
            return;
        }
        order_.push_back(key);
        position_.emplace(key, std::prev(order_.end()));
        if (order_.size() > capacity_) {
            // 先复制键：erase 会删除表头节点，指向节点内键的引用随即失效。
            Key oldest = order_.front();
            erase(oldest);
        }
    }
    std::optional<Value> get(const Key& key) override {
        auto value = inner_->get(key);
        auto it = position_.find(key);
        // 只有命中才更新顺序；查询不存在的键不会占用缓存容量。
        if (value && it != position_.end())
            order_.splice(order_.end(), order_, it->second);
        return value;
    }
    void erase(const Key& key) override {
        auto it = position_.find(key);
        if (it != position_.end()) {
            // 同步清除顺序节点和位置索引，然后由内层删除实际的键值对。
            order_.erase(it->second);
            position_.erase(it);
        }
        inner_->erase(key);
    }
};

class StatsCache final : public CacheDecorator {
    std::size_t requests_ = 0, hits_ = 0;
public:
    using CacheDecorator::CacheDecorator;
    std::optional<Value> get(const Key& key) override {
        // 每次读取都计入请求数；内层返回有效值后才计为命中。
        ++requests_;
        auto value = inner_->get(key);
        if (value) ++hits_;
        return value;
    }
    void report() const {
        std::cout << "hits/requests = " << hits_ << "/" << requests_ << "\n";
    }
};

int main() {
    StatsCache stats(std::make_unique<LruCache>(std::make_unique<MapCache>(), 2));
    Cache& cache = stats;
    auto read = [&](const Key& key) {
        std::cout << "get " << key << " -> " << cache.get(key).value_or("MISS") << "\n";
    };
    cache.put("A", "Alice");
    cache.put("B", "Bob");
    read("A");  // 顺序从 A、B 变为 B、A；下一次插入将淘汰 B。
    cache.put("C", "Chen");
    read("B");
    read("A");
    read("C");
    stats.report();
}
