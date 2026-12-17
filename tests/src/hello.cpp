/*
 * hello.cpp - C++ with libc++: iostream, containers, exceptions, std::thread,
 * and a thread_local object with a destructor (needs __cxa_thread_atexit).
 *
 * Build (Linux; runs on the host):
 *   zigwrap c++ -target x86_64-linux-gnu.2.12 -std=c++17 hello.cpp -o hello-cpp
 * Build (FreeBSD 11):
 *   zigwrap c++ -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 -std=c++17 hello.cpp -o hello-cpp
 * Expected output when run: "cpp ok 45 caught tls-dtor=1"
 */
#include <atomic>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <thread>
#include <vector>

static std::atomic<int> dtor_count{0};

struct Tls {
    ~Tls() { dtor_count++; }
    int v = 1;
};

static thread_local Tls tls;

int main()
{
    std::vector<int> v(10);
    std::iota(v.begin(), v.end(), 0);
    int sum = std::accumulate(v.begin(), v.end(), 0);

    const char *msg = "";
    try { throw std::runtime_error("caught"); }
    catch (const std::exception &e) { msg = e.what(); }

    std::thread t([] { tls.v++; });   /* the destructor runs when this thread exits */
    t.join();

    std::cout << "cpp ok " << sum << " " << msg << " tls-dtor=" << dtor_count << std::endl;
    return (sum == 45 && dtor_count == 1) ? 0 : 1;
}
