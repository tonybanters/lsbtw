#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>

struct entry {
    char name[64];
    struct stat st;
};

void mode_string(mode_t mode, char *str) {
    if (S_ISDIR(mode))       str[0] = 'd';
    else if (S_ISLNK(mode))  str[0] = 'l';
    else if (S_ISCHR(mode))  str[0] = 'c';
    else if (S_ISBLK(mode))  str[0] = 'b';
    else if (S_ISFIFO(mode)) str[0] = 'p';
    else if (S_ISSOCK(mode)) str[0] = 's';
    else                     str[0] = '-';

    str[1] = (mode & S_IRUSR) ? 'r' : '-';
    str[2] = (mode & S_IWUSR) ? 'w' : '-';
    str[3] = (mode & S_IXUSR) ? 'x' : '-';
    str[4] = (mode & S_IRGRP) ? 'r' : '-';
    str[5] = (mode & S_IWGRP) ? 'w' : '-';
    str[6] = (mode & S_IXGRP) ? 'x' : '-';
    str[7] = (mode & S_IROTH) ? 'r' : '-';
    str[8] = (mode & S_IWOTH) ? 'w' : '-';
    str[9] = (mode & S_IXOTH) ? 'x' : '-';
    str[10] = '\0';
}


int get_long_information(const char* dir, const char *name, char *perms, char *nlink, char *owner, char* group, char *size, char *timebuf) {
    char fullpath[4096];
    snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, name);

    struct stat st;
    if (lstat(fullpath, &st) < 0) {
        perror(name);
        return -1;
    }
    mode_string(st.st_mode, perms);

    struct passwd *pw = getpwuid(st.st_uid);
    struct group  *gr = getgrgid(st.st_gid);

    struct tm *tm = localtime(&st.st_mtim.tv_sec);
    strftime(timebuf, 64, "%b %e %H:%M", tm);

    
    strcpy(owner, pw->pw_name);
    strcpy(group, gr->gr_name);
    snprintf(nlink, 64, "%lu", (unsigned long)st.st_nlink);
    snprintf(size, 64, "%lld", (long long)st.st_size);
}

struct alignment {
    int m_nlink;
    int m_size;
    int m_owner;
    int m_group;
    int m_timebuf;
};

struct s_entry {
    char   name[64];
    char   perms[64];
    char   nlink[64];
    char   owner[64];
    char   group[64];
    char    size[64];
    char timebuf[64];
};

int alignment_calculator_and_info(const char *path, struct alignment *align, struct s_entry *sentry, int *max_entry) {
    DIR *dir;
    struct dirent *entry;

    dir = opendir(path);
    if (!dir) {
        perror("opendir");
        return -1;
    }
     
    int i = 0;
    while ((entry = readdir(dir)) != NULL) {
        strcpy(sentry[i].name, entry->d_name);
        get_long_information(path, sentry[i].name, sentry[i].perms, sentry[i].nlink, sentry[i].owner, sentry[i].group, sentry[i].size, sentry[i].timebuf);
        int nlink_w = strlen(sentry[i].nlink);
        int owner_w = strlen(sentry[i].owner);
        int group_w = strlen(sentry[i].group);
        int size_w = strlen(sentry[i].size);
        int timebuf_w = strlen(sentry[i].timebuf);
        if (align->m_nlink < nlink_w) {
            align->m_nlink = nlink_w;
        } 
        if (align->m_owner < owner_w) {
            align->m_owner = owner_w;
        }
        if (align->m_group < group_w) {
            align->m_group = group_w;
        }
        if (align->m_size < size_w) {
            align->m_size = size_w;
        }
        if (align->m_timebuf < timebuf_w) {
            align->m_timebuf = timebuf_w;
        }
        i++;
    }
    *max_entry = i;
    return i;
}


void print_long(const char *dir, struct alignment align, struct s_entry sentry) {   
    printf("%s %*s %-*s %-*s %-*s %*s %s\n",
       sentry.perms,
       align.m_nlink, sentry.nlink,
       align.m_owner, sentry.owner,
       align.m_group, sentry.group,
       align.m_size, sentry.size,
       align.m_timebuf, sentry.timebuf,
       sentry.name
    );

}

int show_all = 0;
int long_format = 0;

int main (int argc, char *argv[]) {
    int opt;

    while((opt = getopt(argc, argv, "al")) != -1){
        switch (opt) {
            case 'a':
                show_all = 1;
                break;
            case 'l':
                long_format = 1;
                break;
            default:
                fprintf(stderr, "usage: %s [-al] [path]\n", argv[0]);
                return 1;
        }
    }

    const char *path = (optind < argc) ? argv[optind] : ".";
    struct alignment align;
    struct s_entry sentry[4096];
    int max_entry = 0;
    int out = alignment_calculator_and_info(path, &align, sentry, &max_entry);
    for (int i = 0; i < max_entry; i++) {
        if (show_all != 1 && sentry[i].name[0] == '.') continue;
        if (long_format == 1) {
            print_long(path, align, sentry[i]);
        } else {
            printf("%s ", sentry[i].name);
        }
    }

   return 0;
}
