// Headless renderer: writes PPM frames for visual review and prints hashes
// used by the golden-frame tests.

#include "nop/engine.hpp"
#include "nop/ui/canvas.hpp"
#include "nop/ui/screen.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

void writePpm(const std::filesystem::path& path,
              const nop::ui::Canvas& canvas) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << canvas.width() << " " << canvas.height() << "\n255\n";
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            const auto c = canvas.pixels()[y * canvas.width() + x];
            const char rgb[3] = {
                char((c >> 16) & 0xff),
                char((c >> 8) & 0xff),
                char(c & 0xff),
            };
            out.write(rgb, 3);
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path outDir =
        argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path(".");
    std::filesystem::create_directories(outDir);

    nop::Engine engine;
    engine.prepare(48000.0);
    nop::ui::Canvas canvas(640, 320);
    nop::ui::Screen screen;

    screen.drawBoot(canvas, 0);
    writePpm(outDir / "boot.ppm", canvas);
    std::printf("boot  %016llx\n",
                static_cast<unsigned long long>(canvas.hash()));

    screen.drawSynth(canvas, engine, 2000);
    writePpm(outDir / "synth.ppm", canvas);
    std::printf("synth %016llx\n",
                static_cast<unsigned long long>(canvas.hash()));
    return 0;
}
