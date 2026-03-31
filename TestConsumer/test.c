#include <dlfcn.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
    const char *lib_path = argc > 1 ? argv[1] : "./NativeLib.so";

    printf("Loading %s...\n", lib_path);
    fflush(stdout);
    void *h = dlopen(lib_path, RTLD_NOW);
    if (!h) {
        fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 1;
    }
    printf("Loaded OK\n");
    fflush(stdout);

    int (*Hello)(void) = (int (*)(void))dlsym(h, "Hello");
    if (!Hello) {
        fprintf(stderr, "dlsym failed: %s\n", dlerror());
        return 1;
    }

    printf("Calling Hello()...\n");
    fflush(stdout);
    int result = Hello();
    printf("Hello() returned: %d\n", result);

    return 0;
}
