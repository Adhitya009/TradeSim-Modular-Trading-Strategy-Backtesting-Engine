#include <iostream>
#include "Application.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: tradesim <config_file>\n"
                  << "Example: tradesim config/tradesim.cfg\n";
        return 1;
    }

    Application app(argv[1]);
    return app.run();
}
