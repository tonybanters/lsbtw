#include <dirent.h>
#include <grp.h>
#include <pwd.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "colors.h"

void mode_string(mode_t mode, char *str) {

  // Get file type
  if (S_ISDIR(mode))
    str[0] = 'd';
  else if (S_ISLNK(mode))
    str[0] = 'l';
  else if (S_ISCHR(mode))
    str[0] = 'c';
  else if (S_ISBLK(mode))
    str[0] = 'b';
  else if (S_ISFIFO(mode))
    str[0] = 'p';
  else if (S_ISSOCK(mode))
    str[0] = 's';
  else
    str[0] = '-';

  // USer permissions check
  str[1] = (mode & S_IRUSR) ? 'r' : '-';
  str[2] = (mode & S_IWUSR) ? 'w' : '-';
  str[3] = (mode & S_IXUSR) ? 'x' : '-';

  // Group permissions check
  str[4] = (mode & S_IRGRP) ? 'r' : '-';
  str[5] = (mode & S_IWGRP) ? 'w' : '-';
  str[6] = (mode & S_IXGRP) ? 'x' : '-';

  // Other permissions check
  str[7] = (mode & S_IROTH) ? 'r' : '-';
  str[8] = (mode & S_IWOTH) ? 'w' : '-';
  str[9] = (mode & S_IWUSR) ? 'x' : '-';

  str[10] = '\0'; // Error catch
}

// Converts bytes to standard sizes
void format_size(double bytes, char *buf, size_t buf_size) {
  const char *units[] = {"B", "K", "M", "G", "T", "P"};
  int unit = 0;

  while (bytes >= 1024.0 && unit < 5) {
    bytes /= 1024.0;
    unit++;
  }

  if (unit == 0) {
    snprintf(buf, buf_size, "%ld", (long)bytes);
  } else {
    snprintf(buf, buf_size, "%.1f%s", bytes, units[unit]);
  }
}

const char *color_name(const char *modes, const char *name) {
  static char buf[256];
  const char *color = "\033[0m";

  if (modes[0] == 'd') {
    color = "\033[1;34m";
  } else if (modes[0] == 'l') {
    color = "\033[1;36m";
  } else if (strchr(modes, 'x') != NULL) {
    color = "\033[1;32m";
  }

  snprintf(buf, sizeof(buf), "%s%s\033[0m", color, name);
  return buf;
}

void print_long(const char *dir, const char *name) {
  char fullpath[4096]; // Path max on linux, the longest a file path can be on
                       // linux
  snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, name);

  struct stat st;

  if (lstat(fullpath, &st) < 0) {
    perror(name);
    return;
  }

  char modes[11];
  mode_string(st.st_mode, modes);

  struct passwd *pw = getpwuid(st.st_uid);
  const char *user = pw ? pw->pw_name : "?";

  // struct group *gr = getgrgid(st.st_uid);
  // const char *group = gr ? gr->gr_name : "?";

  char timebuf[64];

  struct tm *tm = localtime(&st.st_mtim.tv_sec);

  strftime(timebuf, sizeof(timebuf), "%e %b %H:%M", tm);

  char sizebuf[16];
  format_size((long)st.st_size, sizebuf, sizeof(sizebuf));

  char formatted_size[32];
  snprintf(formatted_size, sizeof(formatted_size), "%6s", sizebuf);

  printf("%s %6s %s %s %s\n", modes, red(formatted_size), blue(user),
         yellow(timebuf), color_name(modes, name));
}

void print_normal(const char *dir, const char *name) {
  char fullpath[4096]; // Path max on linux, the longest a file path can be on
                       // linux
  snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, name);

  struct stat st;

  if (lstat(fullpath, &st) < 0) {
    perror(name);
    return;
  }

  char modes[11];
  mode_string(st.st_mode, modes);

  printf("%s\n", color_name(modes, name));
}

int skip_hidden(const struct dirent *entry) { return entry->d_name[0] != '.'; }

int show_all = 0;
int long_format = 0;

int main(int argc, char *argv[]) {

  int opt;

  while ((opt = getopt(argc, argv, "al")) != -1) {
    switch (opt) {
    case 'a':
      show_all = 1;
      break;
    case 'l':
      long_format = 1;
      break;
    default:
      fprintf(stderr, "Usage: %s [-al] [path]\n", argv[0]);
      return 1;
    }
  }

  const char *path = (optind < argc) ? argv[optind] : ".";

  DIR *dir = opendir(path);
  if (!dir) {
    perror("lsbtw");
    return 1;
  }

  struct dirent **namelist;
  int n;

  n = scandir(path, &namelist, show_all ? NULL : skip_hidden, alphasort);
  if (n == -1) {
    perror("scandir");
    exit(EXIT_FAILURE);
  }

  for (int i = 0; i < n; i++) {
    if (long_format) {
      print_long(path, namelist[i]->d_name);
    } else {
      print_normal(path, namelist[i]->d_name);
    }

    free(namelist[i]);
  }

  free(namelist);

  closedir(dir);

  return 0;
}
