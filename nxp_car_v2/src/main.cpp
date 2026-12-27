#include "kitty/app/Car.hpp"
#include "kitty/platform/rt1062/Board.hpp"

int main() {
    kitty::rt1062::Board board;
    kitty::Car          car{board};

    car.init();
    for (;;) {
        car.proc();
    }
    return 0;
}
