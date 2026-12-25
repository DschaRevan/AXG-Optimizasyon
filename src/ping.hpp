#pragma once
#include "ortak.hpp"
#include <iphlpapi.h>
#include <icmpapi.h>
#include <thread>
#include <mutex>
#include <algorithm>
#ifndef AXG_HEDEF
#define AXG_HEDEF {"1.1.1.1", "8.8.8.8", "9.9.9.9"}
#endif
inline double anSaniye() { static LARGE_INTEGER f; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }

// Bir adrese sabit aralıkla ping. Her nesne kendi iş parçacığında.
struct Pingci {
    DWORD adres; std::vector<double> v; std::mutex m; std::atomic<bool> bit{false}; double aralik; bool hepDur; std::thread t;
    explicit Pingci(DWORD a, double ara = 0.1, bool testle = true) : adres(a), aralik(ara), hepDur(testle) { t = std::thread([this] {
        HANDLE h = IcmpCreateFile(); if (h == INVALID_HANDLE_VALUE) return; char veri[32] = "AXG"; BYTE c[sizeof(ICMP_ECHO_REPLY) + 64]; double s = anSaniye();
        while (!bit && !(hepDur && g_dur)) {
            double a0 = anSaniye(); DWORD n = IcmpSendEcho(h, adres, veri, sizeof veri, 0, c, sizeof c, 1000); double ms = (anSaniye() - a0) * 1000; auto* r = (ICMP_ECHO_REPLY*)c;
            { std::lock_guard<std::mutex> k(m); v.push_back(n && r->Status == IP_SUCCESS ? ms : -1); }
            s += aralik; double b = s - anSaniye(); if (b <= 0) s = anSaniye(); else while (b > 0 && !bit) { Sleep((DWORD)(std::min(b, 0.2) * 1000)); b = s - anSaniye(); }
        }
        IcmpCloseHandle(h); }); }
    void dur() { bit = true; if (t.joinable()) t.join(); }
    double sonuncu() { std::lock_guard<std::mutex> k(m); return v.empty() ? -2 : v.back(); }
    std::vector<double> kopya() { std::lock_guard<std::mutex> k(m); return v; }
    ~Pingci() { dur(); }
};

