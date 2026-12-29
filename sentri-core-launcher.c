#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define VERSION "0.1"
#define VERSION_NAME "Core"

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

int run_command(const char *command)
{
    int status = system(command);
    if (status != 0)
    {
        fprintf(stderr, "Command failed to run, exit code: %d, command: %s\n", status, command);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

void create_rootfs_structure()
{
    mkdir("rootfs", 0755);
    mkdir("rootfs/bin", 0755);
    mkdir("rootfs/proc", 0755);
    mkdir("rootfs/dev", 0755);
    mkdir("rootfs/sys", 0755);
}

void install_or_update_roestinit_repo()
{
    int exit_code = 0;
    if (access("./Roestinit", F_OK) == 0)
    {
        exit_code = run_command("git -C Roestinit/ pull");

    } else {
        exit_code = run_command("git clone --depth 1 https://github.com/RedstoneCoreDev/Roestinit");
    }

    if (exit_code != 0)
    {
        fprintf(stderr, "Failed to install or update the Röstinit repository\n");
    }
}

int compile_roestinit()
{
    int exit_code = run_command("cc -O2 -Wall -Wextra -o ./rootfs/init -static ./Roestinit/init.c");
    if (exit_code == 1)
    {
        exit_code = run_command("clang -O2 -Wall -Wextra -o ./rootfs/init -static ./Roestinit/init.c");
    }
    if (exit_code == 1)
    {
        exit_code = run_command("gcc -O2 -Wall -Wextra -o ./rootfs/init -static ./Roestinit/init.c");
    }
    if (exit_code == 1)
    {
        fprintf(stderr, "Error: couldn't compile Röstinit via cc, clang or gcc.\n");
        return EXIT_FAILURE;
    }
    run_command("chmod +x ./rootfs/init");
    return EXIT_SUCCESS;
}

int download_and_install_busybox()
{
    if (access("./rootfs/bin/busybox", F_OK) != 0)
    {
        if (run_command("curl -fSL https://busybox.net/downloads/binaries/1.35.0-x86_64-linux-musl/busybox -o ./rootfs/bin/busybox"))
        {
            fprintf(stderr, "Failed to download BusyBox\n");
            return EXIT_FAILURE;
        }
    }
    run_command("chmod +x ./rootfs/bin/busybox");

    if (access("./rootfs/bin/sh", F_OK) != 0)
    {
        if (run_command("sudo chroot rootfs /bin/busybox --install -s /bin"))
        {
            fprintf(stderr, "Failed to install BusyBox\n");
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}

int main()
{
    create_rootfs_structure();

    install_or_update_roestinit_repo();
    if (compile_roestinit() != 0)
    {
        fprintf(stderr, "Failed to compile Röstinit\n");
        return EXIT_FAILURE;
    }

    if (download_and_install_busybox())
    {
        fprintf(stderr, "Failed to download and install BusyBox\n");
        return EXIT_FAILURE;
    }

    // generate cpio archive
    if (run_command("cd rootfs && find . -print0 | cpio --null -ov --format=newc > ../rootfs.cpio && cd .."))
    {
        fprintf(stderr, "Failed to generate a cpio archive\n");
        return EXIT_FAILURE;
    }
    // launch qemu
    run_command("qemu-system-x86_64 -kernel ./vmlinuz -initrd ./rootfs.cpio -m 512M -nographic -append 'console=ttyS0 rdinit=/init'");

    return EXIT_SUCCESS;
}
