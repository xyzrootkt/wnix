#include <wnix/vga_text.hpp>

extern "C" void kmain() {
    wnix::VgaTextMode vga;
    vga.clear();
    vga.write(0, 0, "@PROJECT_NAME_TITLE@ VGA text mode", wnix::VgaColor::light_green);

    for (;;) {
        asm volatile("hlt");
    }
}
