// Offline oscillator cost only. No audio device, plug-in, MIDI or playback.
#include "voice.hpp"
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct Saw { double phase, step, left, right; };
struct Frame { double left = 0, right = 0; };
using Block = std::array<Frame, 128>;

std::vector<Saw> prepare(int voices, int density, int rate) {
    std::vector<Saw> saws;
    // Four groups of eight for the 32-voice case. Each voice has two banks.
    for (int v = 0; v < voices; ++v) {
        for (int bank = 0; bank < 2; ++bank) {
            for (int j = 0; j < density; ++j) {
                const double x = density == 1 ? 0.0 : 2.0*j/(density-1)-1;
                const double pitch = 36 + (v*7)%48 + (18*x + (bank ? 3 : -3))/100;
                const double hz = 440*std::exp2((pitch-69)/12);
                const double angle = (1 + .8*x)*memorylab::pi/4;
                const double gain = 1.0/(voices*2*density);
                saws.push_back({std::fmod(saws.size()*.61803398875,1.0), hz/rate,
                                gain*std::cos(angle), gain*std::sin(angle)});
            }
        }
    }
    return saws;
}

void render(const memorylab::OscillatorBank& bank, std::vector<Saw>& saws, Block& out) {
    for (auto& frame : out) {
        frame = {};
        for (auto& s : saws) {
            const double y = bank.saw(s.phase, s.step);
            frame.left += y*s.left;
            frame.right += y*s.right;
            s.phase += s.step;
            if (s.phase >= 1) s.phase -= 1;
        }
    }
}

using Bank = memorylab::OscillatorBank;
void cached(const Bank& bank, std::vector<Saw>& saws, Block& out) {
    out.fill({});
    for (auto& s : saws) {
        // Rebuild once per block, including setup cost in every measurement.
        const auto view = bank.fixedSaw(s.step);
        double phase = s.phase;
        for (auto& frame : out) {
            const double y = view.sample(phase);
            frame.left += y*s.left;
            frame.right += y*s.right;
            phase += s.step;
            if (phase >= 1) phase -= 1;
        }
        s.phase = phase;
    }
}

bool check(const Bank& bank) {
    for (int level=0; level<=11; ++level) {
        for (double offset : {-.00001,0.,.00001}) {
            const double dt = .45/std::exp2(level+offset);
            const auto view = bank.fixedSaw(dt);
            for (int i=0; i<8192; ++i) {
                const double phase = i/8192.;
                if (view.sample(phase)!=bank.saw(phase,dt)) return false;
            }
        }
    }
    return true;
}

bool measure(const Bank& bank, int voices, int density, int rate) {
    using Clock = std::chrono::steady_clock;
    auto saws = prepare(voices,density,rate);
    auto other = saws;
    Block block{}, fast{};
    render(bank,saws,block);
    cached(bank,other,fast);
    std::array<double,101> times{}, optimized{};
    double energy = 0;
    auto timed = [&](auto fn,auto& state,Block& output) {
        const auto start = Clock::now();
        fn(bank,state,output);
        return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    };
    for (size_t i=0;i<times.size();++i) {
        if(i%2) times[i]=timed(render,saws,block);
        optimized[i]=timed(cached,other,fast);
        if(!(i%2)) times[i]=timed(render,saws,block);
        for (size_t j=0;j<block.size();++j) {
            const auto& f=block[j];
            if(f.left!=fast[j].left || f.right!=fast[j].right) {
                std::cerr << "Stereo mismatch at block " << i << ", frame " << j << '\n';
                return false;
            }
            energy += f.left*f.left + f.right*f.right;
        }
    }
    if (!std::isfinite(energy) || energy <= 0) return false;
    std::sort(times.begin(),times.end());
    std::sort(optimized.begin(),optimized.end());
    const double budget = 1e6*block.size()/rate;
    std::cout << rate << ',' << voices << ',' << density << ',' << saws.size()
              << ',' << budget << ',' << times[50] << ',' << times[95]
              << ',' << times[95]*100/budget << ',' << optimized[50] << ',' << optimized[95]
              << ',' << optimized[95]*100/budget << ',' << times[50]/optimized[50] << '\n';
    return true;
}
}

int main(int argc, char** argv) {
    const bool extreme = argc == 2 && std::string(argv[1]) == "--extreme";
    if (argc != 1 && !extreme) return 2;
    std::cerr << "CPU warning: dense unison may exhaust the audio block budget. "
                 "Offline, single-threaded test only.\n";
    memorylab::OscillatorBank bank;
    bank.prepare();
    if(!check(bank)) { std::cerr << "Bank boundary mismatch\n"; return 1; }
    std::cout << "rate,voices,saws_per_bank,total_saws,budget_us,median_us,p95_us,p95_budget_pct,cached_median_us,cached_p95_us,cached_p95_pct,median_speedup\n";
    for (int rate : {48000,96000}) {
        if (!measure(bank,8,1,rate)) return 1;
        for (int density : {1,7,9})
            if (!measure(bank,32,density,rate)) return 1;
        if (extreme)
            for (int density : {16,32,64})
                if (!measure(bank,128,density,rate)) return 1;
    }
}
