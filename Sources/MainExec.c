#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *const TARGET_PATTERNS[] = {
    "audioserver",
    "hardware.audio",
    "hardware.bluetooth.audio",
    "audio.primary",
    "audio@",
    "vendor.qti.hardware.pal",
    "mediaserver",
    "media.codec",
    "media.swcodec",
    "media.extractor",
    "com.android.bluetooth",
    NULL,
};

static int run_command(char *const argv[])
{
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }

    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            if (devnull > STDERR_FILENO) {
                close(devnull);
            }
        }
        execvp(argv[0], argv);
        _exit(127);
    }

    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            return -1;
        }
    }

    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void run_settings(const char *key, const char *value)
{
    char *argv[] = {
        "settings", "put", "global", (char *)key, (char *)value, NULL,
    };
    run_command(argv);
}

static void run_setprop(const char *key, const char *value)
{
    char *argv[] = {
        "setprop", (char *)key, (char *)value, NULL,
    };
    run_command(argv);
}

static void boost_process(pid_t pid)
{
    char pidbuf[32];
    snprintf(pidbuf, sizeof(pidbuf), "%d", (int)pid);

    char *renice_argv[] = {
        "renice", "-n", "-20", "-p", pidbuf, NULL,
    };
    run_command(renice_argv);

    char *chrt_argv[] = {
        "chrt", "-f", "-p", "99", pidbuf, NULL,
    };
    run_command(chrt_argv);

    char *ionice_argv[] = {
        "ionice", "-c", "1", "-n", "0", "-p", pidbuf, NULL,
    };
    run_command(ionice_argv);
}

static int read_cmdline(const char *path, char *buffer, size_t size)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }

    ssize_t length = read(fd, buffer, size - 1);
    close(fd);

    if (length <= 0) {
        return -1;
    }

    for (ssize_t i = 0; i < length; i++) {
        if (buffer[i] == '\0') {
            buffer[i] = '\0';
            return 0;
        }
    }
    buffer[length] = '\0';
    return 0;
}

static int matches_target(const char *cmdline)
{
    for (size_t i = 0; TARGET_PATTERNS[i] != NULL; i++) {
        if (strstr(cmdline, TARGET_PATTERNS[i]) != NULL) {
            return 1;
        }
    }
    return 0;
}

static int is_pid_name(const char *name)
{
    if (name[0] == '\0') {
        return 0;
    }
    for (size_t i = 0; name[i] != '\0'; i++) {
        if (name[i] < '0' || name[i] > '9') {
            return 0;
        }
    }
    return 1;
}

static void scan_audio_processes(void)
{
    DIR *proc_dir = opendir("/proc");
    if (proc_dir == NULL) {
        return;
    }

    pid_t self_pid = getpid();
    struct dirent *entry;

    while ((entry = readdir(proc_dir)) != NULL) {
        if (!is_pid_name(entry->d_name)) {
            continue;
        }

        char *endptr = NULL;
        long pid_value = strtol(entry->d_name, &endptr, 10);
        if (endptr == entry->d_name || *endptr != '\0' || pid_value <= 0) {
            continue;
        }

        pid_t pid = (pid_t)pid_value;
        if (pid == self_pid) {
            continue;
        }

        char path[64];
        int written = snprintf(path, sizeof(path), "/proc/%s/cmdline", entry->d_name);
        if (written < 0 || (size_t)written >= sizeof(path)) {
            continue;
        }

        char cmdline[4096];
        if (read_cmdline(path, cmdline, sizeof(cmdline)) != 0) {
            continue;
        }

        if (matches_target(cmdline)) {
            boost_process(pid);
        }
    }

    closedir(proc_dir);
}

static int file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static int is_enhanced_build(void)
{
    char exe_path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (length <= 0 || (size_t)length >= sizeof(exe_path)) {
        return file_exists("/data/adb/modules/Xionx/enhanced.flag");
    }
    exe_path[length] = '\0';

    char *slash = strrchr(exe_path, '/');
    if (slash != NULL) {
        *slash = '\0';
    }
    slash = strrchr(exe_path, '/');
    if (slash != NULL) {
        *slash = '\0';
    } else {
        return 0;
    }

    char marker_path[PATH_MAX];
    int written = snprintf(marker_path, sizeof(marker_path), "%s/enhanced.flag", exe_path);
    if (written < 0 || (size_t)written >= sizeof(marker_path)) {
        return 0;
    }
    return file_exists(marker_path);
}

static void apply_enhanced_settings(void)
{
    run_setprop("debug.audio.hal", "0");
    run_setprop("debug.audio.policy", "0");
}

int main(void)
{
    run_settings("audio_safe_volume_state", "0");
    run_settings("bluetooth_a2dp_supports_optional_codecs_enabled", "1");
    run_settings("bluetooth_a2dp_src_codec_priority", "1000000");

    scan_audio_processes();

    if (is_enhanced_build()) {
        apply_enhanced_settings();
    }

    return 0;
}
