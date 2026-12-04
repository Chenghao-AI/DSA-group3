#include <Poco/CountingStream.h>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    std::ifstream file("input.txt");
    if (!file) {
        std::cerr << "cannot open input.txt\n";
        return 1;
    }

    Poco::CountingInputStream in(file);

    std::string line;
    while (std::getline(in, line)) {
        std::cout << line << '\n';
    }

    std::cout << "chars=" << in.chars()
              << " lines=" << in.lines()
              << " pos=" << in.pos() << '\n';
    return 0;
}


// 1. 装饰搭建（从内到外组装对象链，所有权通过 std::move 逐层移交）
auto base = std::make_unique<MapCache>();                   // 基底存储：只管存/取键值对
auto lru  = std::make_unique<LruCache>(std::move(base), 2); // 加第1层装饰：容量为 2 的 LRU 淘汰
StatsCache stats(std::move(lru));                           // 加第2层装饰：命中率统计（拥有整条链）

Cache& cache = stats;                                       // 统一接口：调用方只认抽象基类 Cache&

// 1. 前置写入：先放入 A、B
cache.put("A", "Alice");
cache.put("B", "Bob");

auto res1 = cache.get("A");// 2.取A

cache.put("C", "Chen");//3.取B  

auto res2 = cache.get("B");   
stats.report();             