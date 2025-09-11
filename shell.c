#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/utsname.h>
#include <ctype.h>
#include <sys/wait.h>
#include <signal.h>

int debug_i = 0;
char shell[8] = "mysh";
int status_i = 0;
char proc_path[100] = "/proc";
int diff = -1;

void sigchld_handler (int signum)
{
  int pid, status, serrno;
  serrno = errno;
  while (1)
    {
      pid = waitpid (WAIT_ANY, &status, WNOHANG);
      if (pid < 0)
        {
          break;
        }
      if (pid == 0)
        break;
    }
  errno = serrno;
}
void setup_sigchld_handler() {
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART; 
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction");
        exit(1);
    }
}
void debug(char* tokens[], int argc) {
    char* end;
    if (debug_i) {
        printf("Executing builtin 'debug' in foreground\n");
    }
    if(argc == 1) {
        printf("%d\n", debug_i);
    } else {
        int val = strtol(tokens[1], &end, 10);
        if (argc == 2 && *end == '\0') {
        debug_i = val;
        } else {
        debug_i = 0;
        }
    }
}
void prompt(char* tokens[], int argc) {
    if (argc == 1) {
        printf("%s\n", shell);
        status_i = 0;
    } else {
        if (argc == 2 && strlen(tokens[1]) <= 8) {
            strcpy(shell, tokens[1]);
            status_i = 0;
        } else {
            status_i = 1;
        }

    }
}
void status() {
    printf("%d\n", status_i);
}
void exit_fake(char* tokens[], int argc) {
    if (argc == 1) {
        exit(status_i);
    } else {
        char* end;
        int val = strtol(tokens[1], &end, 10);
        if (argc == 2 && *end == '\0') {
            exit(val);
        }
    }
}
void print(char* tokens[], int argc) {
    char string[100] = "";
    char* space = " ";
    for (int i = 1; i < argc; i++) {
        if(i == 1) {
            strcat(string, tokens[i]);
        } else {
            strcat(string, space);
            strcat(string, tokens[i]);
        }
    }
    printf("%s", string);
    status_i = 0;
}
void echo(char* tokens[], int argc) {
    char string[100] = "";
    char* space = " ";
    for (int i = 1; i < argc; i++) {
        if(i == 1) {
            strcat(string, tokens[i]);
        } else {
            strcat(string, space);
            strcat(string, tokens[i]);
        }
    }
    printf("%s\n", string);
    status_i = 0;
}
void len(char* tokens[], int argc) {
    int len = 0;
    for (int i = 1; i < argc; i++) {
         len += strlen(tokens[i]);
    }
    printf("%d\n", len);
    status_i = 0;
}
void sum(char* tokens[], int argc) {
    int sum = 0;
    char* end;
    for (int i = 1; i < argc; i++) {
        int val = strtol(tokens[i], &end, 10);
        if (*end == '\0') {
            sum += atoi(tokens[i]);
        } else {
            sum = 0;
            break;
        }
    }
    printf("%d\n", sum);
    status_i = 0;
}
void calc(char* tokens[], int argc) {
    int num1 = atoi(tokens[1]);
    int num2 = atoi(tokens[3]);
    char a = *tokens[2];
    int calc;
    switch(a) {
        case '+':
            calc = num1 + num2;
            break;
        case '-':
            calc = num1 - num2;
            break;
        case '*':
            calc = num1 * num2;
            break;
        case '/':
            calc = num1 / num2;
            break;
        case '%':
            calc = num1 % num2;
            break;
    }
    printf("%d\n", calc);
    status_i = 0;
}
void basename(char* tokens[], int argc) {
    if (argc == 2) {
        char* temp = (char*) malloc(sizeof(char) * 100);
        char* base = temp;
        strcpy(temp, tokens[1]);
        for (int i = strlen(temp)-1; i >= 0; i--) {
            if (temp[i] == '/' && strcmp(tokens[1], "/") != 0) {
                base = base + (i+1);
                break;
            }
        }
        printf("%s\n", base);
        free(temp);
        status_i = 0;
    } else {
        status_i = 1;
    }
}
void dirname(char* tokens[], int argc) {
    if (argc == 2) {
        char temp[100];
        strcpy(temp, tokens[1]);
        for (int i = strlen(temp)-1; i >= 0; i--) {
            if (temp[i] == '/') {
                temp[i] = '\0';
                break;
            }
        }
        printf("%s\n", temp);
        status_i = 0;
    } else {
        status_i = 1;
    }
}
void dirch(char* tokens[], int argc) {
    if (argc == 1) {
        if (chdir("/") != 0) {
            status_i = errno;
            perror("dirch");
        } else {
            status_i = 0;
        }
    } else {
        if (chdir(tokens[1]) != 0) {
            status_i = errno;
            perror("dirch");
        } else {
            status_i = 0;
        }
    }
}
void dirwd(char* tokens[], int argc) {
    char cwd[100];
    char* fake_tokens[2];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        if (argc == 1 || strcmp(tokens[1], "base") == 0) {
            fake_tokens[1] = cwd;
            argc = 2;
            basename(fake_tokens, argc);
        } else {
            printf("%s\n", cwd);
        }
        status_i = 0;  
    } else {
        status_i = errno;
        perror("dirwd");
    }
}
void dirmk(char* tokens[], int argc) {
    if (mkdir(tokens[1], 0777) != 0) {
        status_i = errno;
        perror("dirmk");
    } else {
        status_i = 0;
    }
}
void dirrm(char* tokens[], int argc) {
    if(rmdir(tokens[1]) != 0) {
        status_i = errno;
        perror("dirrm");
    } else {
        status_i = 0;
    }
}
void dirls(char* tokens[], int argc) {
    struct dirent* listi;
    char* trenutni;
    if (argc == 1) {
        trenutni = ".";
    } else {
        trenutni = tokens[1];
    }
    DIR* dir = opendir(trenutni);
    if (dir != NULL) {
        int i = 0;
        while((listi = readdir(dir)) != 0) {
            printf("%s  ", listi->d_name);
        }
        printf("\n");
        closedir(dir);
        status_i = 0;
    } else {
        status_i = errno;
        perror("dirls");
    }
}
void rename_f(char* tokens[], int argc) {
    if(rename(tokens[1], tokens[2]) != 0) {
        status_i = errno;
        perror("rename_f");
    } else {
        status_i = 0;
    }
}
void unlink_f(char* tokens[], int argc) {
    if(unlink(tokens[1]) != 0) {
        status_i = errno;
        perror("unlink_f");
    } else {
        status_i = 0;
    }
}
void remove_f(char* tokens[], int argc) {
    if(remove(tokens[1]) != 0) {
        status_i = errno;
        perror("remove_f");
    } else {
        status_i = 0;
    }
}
void linkhard(char* tokens[], int argc) {
    if(link(tokens[1], tokens[2]) != 0) {
        status_i = errno;
        perror("linkhard");
    } else {
        status_i = 0;
    }
}
void linksoft(char* tokens[], int argc) {
    if(symlink(tokens[1], tokens[2]) != 0) {
        status_i = errno;
        perror("linksoft");
    } else {
        status_i = 0;
    }
}
void linkread(char* tokens[], int argc) {
    char tabela[100];
    int len = readlink(tokens[1], tabela, sizeof(tabela)-1);
    if(len == -1) {
        status_i = errno;
        perror("linkread");
    } else {
        tabela[len] = '\0';
        printf("%s\n", tabela);
        status_i = 0;
    }
}
void linklist(char* tokens[], int argc) {
    struct stat dest_stat;
    if (stat(tokens[1], &dest_stat) != 0) {
        status_i = errno;
        perror("linklist");
    } else {
        struct dirent* listi;
        DIR* dir = opendir(".");
        if (dir != NULL) {
            int i = 0;
            struct stat new_stat;
            while((listi = readdir(dir)) != 0) {
                if (stat(listi->d_name, &new_stat) != 0) {
                    status_i = errno;
                    perror("linklist");
                    return;
                } else {
                    if (new_stat.st_ino == dest_stat.st_ino &&
                        new_stat.st_dev == dest_stat.st_dev) {
                        printf("%s  ", listi->d_name);
                    }
                    
                }
            }
            printf("\n");
            closedir(dir);
            status_i = 0;
        } else {
            status_i = errno;
            perror("linklist");
        }
    }
}
bool copy_paste(int in, int out) {
    char a = 'a';
    int i;
    while ((i = read(in, &a, 1)) > 0) {
        if (write(out, &a, 1) == -1) {
            return false;
        }
    }
    if (i == -1) {
        return false;
    }
    return true;
}
void error_open() {
    status_i = errno;
    perror("cpcat");
}
void error_close() {
    status_i = errno;
    perror("cpcat");
}

void cpcat(char* tokens[], int argc) {
    struct stat info;
    if (argc == 1) {
        if(!copy_paste(0, 1)) {
            status_i = errno;
            perror("cpcat");
            return;
        }
    } else if (argc == 2) {
        if (tokens[1][0] == '-' && tokens[1][1] == '\0') {
            if(!copy_paste(0, 1)) {
                status_i = errno;
                perror("cpcat");
                return;
            }
        } else {
            int f = open(tokens[1], O_RDONLY);
            if (f == -1) {
                error_open(); 
                return;
            }
            if(!copy_paste(f, 1)) {
                status_i = errno;
                perror("cpcat");
                return;
            }
            if (close(f) == -1) {
                error_close();
                return;   
            }
        }
    } else {
        if (tokens[1][0] == '-' && tokens[1][1] == '\0') {
            int f = open(tokens[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (f == -1) {
                error_open();
                return;
            }
            if(!copy_paste(0, f)) {
                status_i = errno;
                perror("cpcat");
                return;
            }
            if (close(f) == -1) {
                error_close();
                return;
            }
        } else {
            int f1 = open(tokens[1], O_RDONLY);
            if (f1 == -1) {
                error_open();
                return;
            } 
            int f2 = open(tokens[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (f2 == -1) {
                error_open();
                return;
            }
            copy_paste(f1, f2);
            if (close(f1) == -1) {
                error_close();
                return;
            } 
            if (close(f2) == -1) {
                error_close();
                return;
            }
        }
    }
    status_i = 0;
}
void pid() {
    printf("%d\n", getpid());
    status_i = 0;
}
void ppid() {
    printf("%d\n", getppid());
    status_i = 0;
}
void uid() {
    printf("%d\n", getuid());
    status_i = 0;
}
void euid() {
    printf("%d\n", geteuid());
    status_i = 0;
}
void gid() {
    printf("%d\n", getgid());
    status_i = 0;
}
void egid() {
    printf("%d\n", getegid());
    status_i = 0;
}
void sysinfo() {
    struct utsname temp;
    if (uname(&temp) == -1) {
        status_i = errno;
        perror("sysinfo"); 
    } else {
        printf("Sysname: %s\n", temp.sysname);
        printf("Nodename: %s\n", temp.nodename);
        printf("Release: %s\n", temp.release);
        printf("Version: %s\n", temp.version);
        printf("Machine: %s\n", temp.machine);
        status_i = 0;
    }
}
void proc(char* tokens[], int argc) {
    if(argc == 1) {
        printf("%s\n", proc_path);
        status_i = 0;
    } else if(access(tokens[1], F_OK | R_OK) == 0) {
        strcpy(proc_path, tokens[1]);
        status_i = 0;
    } else {
        status_i = 1;
    }
}
int je_st(const char *s) {
    while (*s) {
        if (!isdigit(*s++)) return 0;
    }
    return 1;
}
int complare_int(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}
void pids() {
    int pid[100];
    int i = 0;
    DIR *dir = opendir(proc_path);
    if(!dir) {
        status_i = errno;
        perror("pids");
    } else {
        struct dirent *vhod;
        while ((vhod = readdir(dir)) != NULL) {
            if (vhod->d_type == DT_DIR && je_st(vhod->d_name)) {
                pid[i++] = atoi(vhod->d_name);
            }
        }
        qsort(pid, i, sizeof(int), complare_int);
        for (int j = 0; j < i; j++) {
            printf("%d\n", pid[j]);
        }
        closedir(dir);
        status_i = 0;
    }
}
void pinfo() {
    printf("%5s %5s %6s %s\n", "PID", "PPID", "STANJE", "IME");
    int pid[100];
    int i = 0;
    DIR *dir = opendir(proc_path);
    if(!dir) {
        status_i = errno;
        perror("pids");
    } else {
        struct dirent *vhod;
        while ((vhod = readdir(dir)) != NULL) {
            if (vhod->d_type == DT_DIR && je_st(vhod->d_name)) {
                pid[i++] = atoi(vhod->d_name);
            }
        }
        qsort(pid, i, sizeof(int), complare_int);
        char nproc[256], stat[1000], ime[100], stanje;
        int id, ppid;
        for (int j = 0; j < i; j++) {
            snprintf(nproc, sizeof(nproc), "%s/%d/stat", proc_path, pid[j]);
            FILE *f = fopen(nproc, "r");
            if(!f) {
                status_i = errno;
                perror("pids");  
                return;
            } else {
                if (fscanf(f, "%d (%[^)]) %c %d", &id, ime, &stanje, &ppid)) {
                printf("%5d %5d %6c %s\n", id, ppid, stanje, ime);
                fclose(f);
                }
            }
        }
        status_i = 0;
    }
}
void waitone(char* tokens[], int argc) {
    int status1;
    if(argc == 1) {
        pid_t pid = waitpid(WAIT_ANY, &status1, 0);
        if(pid == -1) {
            status_i = 0;
        } else {
            if(WIFEXITED(status1)) {
                status_i = WEXITSTATUS(status1);
            } else {
                status_i = errno;
                perror("waitone");
            }
        }
    } else {
        waitpid(atoi(tokens[1]), &status1, 0);
        status_i = 0;
    }
}
void waitall() {
    int trowaway, trowaway2;
    while((trowaway = wait(&trowaway2)) != -1) {
    }
    status_i = 0;
}
void help() {
    printf("Ukaz: debug level\n\n");
    printf("Opcijski številčni argument level podaja nivo razhroščevanja (debug level).\n");
    printf("Če argument ni podan, se izpiše trenutni nivo razhroščevanja.\n");
    printf("Če pa je podan, se nastavi nivo razhroščevanja na podani level. Če uporabnik poda število v napačni obliki, potem se privzame 0.\n");
    printf("Izpise (izpis vhodne vrstice, simbolov in zaznanih posebnosti izvedbe.), se izpišejo le, če je nivo razhroščevanja večji od 0.\n");
    printf("Začetni nivo razhroščevanja je 0.\n\n");
    printf("Ukaz: prompt poziv\n\n");
    printf("S tem ukazovom izpišemo ali nastavimo izpis pozivnika (prompt).\n");
    printf("Če argument ni podan, potem se izpiše trenutni poziv.\n");
    printf("Če je podan, pa se nastavi nov pozivnik. Podano ime lahko vsebuje do 8 znakov, v primeru daljšega imena, se vrne izhodni status 1.\n\n");
    printf("Ukaz: status\n\n");
    printf("Izpiše se izhodni status zadnjega izvedenega ukaza.\n");
    printf("Ta ukaz izjemoma status pusti nespremenjen.\n\n");
    printf("Ukaz: exit status\n\n");
    printf("Izvajanje lupine se zaključi s podanim izhodnim statusom.\n");
    printf("Če argument ni podan, se lupina konča s statusom zadnjega izvedenega ukaza.\n\n");
    printf("Ukaz: help\n\n");
    printf("Izpiše spisek podprtih ukazov.\n\n");
    printf("Ukaz: print args...\n\n");
    printf("Izpiše podane argumente na standardni izhod (brez končnega skoka v novo vrstico).\n\n");
    printf("Ukaz: echo args...\n\n");
    printf("Kot ukaz print, le da izpiše še skok v novo vrstico.\n\n");
    printf("Ukaz: len args...\n\n");
    printf("Izpiše skupno dolžino vseh argumentov (kot nizi)\n\n");
    printf("Ukaz: sum args...\n\n");
    printf("Sešteje svoje argumente (cela števila) in izpiše vsoto.\n\n");
    printf("Ukaz: calc arg1 op arg2\n\n");
    printf("Nad argumentoma arg1 in arg2 izvede operacijo op in izpiše rezultat.\n");
    printf("Argumenta sta števili.\n");
    printf("Operacija je lahko +, -, *, /,%%.\n\n");
    printf("Ukaz: basename arg\n\n");
    printf("Izpiše osnovno ime podane poti arg, podobno kot ukaz basename.\n");
    printf("Če argument ni podan, je izhodni status enak 1.\n\n");
    printf("Ukaz: dirname arg\n\n");
    printf("Izpiše imenik podane poti arg, podobno kot ukaz dirname.\n");
    printf("Če argument ni podan, je izhodni status enak 1.\n\n");
    printf("Ukaz: dirch imenik\n\n");
    printf("Zamenjava trenutnega delovnega imenika (working directory).\n");
    printf("Če imenika ne podamo, naj skoči na korenski imenik.\n\n");
    printf("Ukaz: dirwd mode\n\n");
    printf("Izpis trenutnega delovnega imenika.\n");
    printf("Če je mode enako full se izpiše celotna pot.\n");
    printf("Če je mode enako base, se izpiše le osnova imena (basename).\n");
    printf("Če argumenta ne podamo, se privzame base.\n\n");
    printf("Ukaz: dirmk imenik\n\n");
    printf("Ustvarjanje podanega imenika.\n\n");
    printf("Ukaz: dirrm imenik\n\n");
    printf("Brisanje podanega imenika.\n\n");
    printf("Ukaz: dirls imenik\n\n");
    printf("Preprost izpis vsebine imenika.\n");
    printf("Izpišejo se le imena datotek, ločena z dvema presledkoma.\n");
    printf("Če imena imenika ne podamo, se privzame trenutni delovni imenik.\n\n");
    printf("Ukaz: rename izvor ponor\n\n");
    printf("Preimenovanje datoteke izvor v ponor.\n\n");
    printf("Ukaz: unlink ime\n\n");
    printf("Odstrani datoteko s podanim imenom.\n");
    printf("Natančneje: odstrani le imeniški vnos s podanim imenom.\n");
    printf("Gre za sistemski klic unlink().\n\n");
    printf("Ukaz: remove ime\n\n");
    printf("Odstranjevanje datoteke ali imenika s podanim imenom.\n");
    printf("Gre za sistemski klic remove().\n\n");
    printf("Ukaz: linkhard cilj ime\n\n");
    printf("Ustvari trdo povezavo s podanim imenom na cilj.\n\n");
    printf("Ukaz: linksoft cilj ime\n\n");
    printf("Ustvari simbolično povezavo s podanim imenom na cilj.\n\n");
    printf("Ukaz: linkread ime\n\n");
    printf("Izpiše cilj podane simbolične povezave.\n\n");
    printf("Ukaz: linklist ime\n\n");
    printf("V trenutnem delovnem imeniku poišče vse trde povezave na datoteko s podanim imenom.\n");
    printf("Povezave se izpišejo ločene z dvema presledkoma.\n\n");
    printf("Ukaz: cpcat izvor ponor\n\n");
    printf("Znana ukaza cp in cat združena v enega\n\n");
    printf("Ukaz: pid\n\n");
    printf("Izpis PID procesa lupine.\n\n");
    printf("Ukaz: ppid\n\n");
    printf("Izpis PID starševskega procesa lupine.\n\n");
    printf("Ukaz: uid\n\n");
    printf("Izpis UID uporabnika, ki je lastnik procesa lupine\n\n");
    printf("Ukaz: euid\n\n");
    printf("Izpis UID uporabnika, ki je aktualni lastnik procesa lupine\n\n");
    printf("Ukaz: gid\n\n");
    printf("Izpis GID skupine, kateri pripada procesa lupine\n\n");
    printf("Ukaz: egid\n\n");
    printf("Izpis GID skupine, kateri aktualno pripada procesa lupine\n\n");
    printf("Ukaz: sysinfo\n\n");
    printf("Izpiše osnovne informacije v sistemu.\n");
    printf("Uporabite sistemski klic uname().\n");
    printf("Izpišite polja: sysname, nodename, release, version, machine.\n\n");
    printf("Ukaz: proc pot\n\n");
    printf("Nastavitev poti do procfs datotečnega sistema.\n");
    printf("Brez argumenta se izpiše trenutna nastavitev. Privzeta nastavitev je /proc.\n");
    printf("Če pa podamo argument, se nastavi nova pot do imenika, ki vsebuje procfs.\n");
    printf("Pred nastavitvijo poti ta ukaz tudi preveri ali podana pot dejansko obstaja.\n");
    printf("Če ne obstaja, se pot ne nastavi in vrne izhodni status 1.\n\n");
    printf("Ukaz: pids\n\n");
    printf("Izpiše PIDe trenutnih procesov, ki jih pridobi iz procfs.\n");
    printf("Vsak pid je izpisan v svoji vrstici.\n\n");
    printf("Ukaz: pinfo\n\n");
    printf("Izpiše informacije o trenutnih procesih (PID, PPID, STANJE, IME), ki jih pridobi iz datoteke stat v procfs.\n\n");
    printf("Ukaz: waitone pid\n\n");
    printf("Počaka na otroka s podanim pidom.\n");
    printf("Če pida ne podamo, počaka na enega poljubnega otroka.\n");
    printf("Če otrok ne obstaja, naj bo zadnji status 0, sicer pa izhodni status končanega otroka.\n\n");
    printf("Ukaz: waitall\n\n");
    printf("Počaka na vse otroke\n");
}
void switch_back(int old_stdin, int old_stdout) {
    fflush(stdout);
    if (old_stdin) {
        dup2(old_stdin, STDIN_FILENO);
        close(old_stdin);
    }
    if(old_stdout) {
        dup2(old_stdout, STDOUT_FILENO);
        close(old_stdout);
    }
}
void find_builtin(char* tokens[], int argc, int diff, int old_stdin, int old_stdout) {
    if (strcmp(tokens[0], "debug") == 0) {
        debug(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "prompt") == 0) {
        prompt(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "status") == 0) {
        status();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "exit") == 0) {
        exit_fake(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "help") == 0) {
        help();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "print") == 0) {
        print(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "echo") == 0) {
        echo(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else if (strcmp(tokens[0], "len") == 0) {
        len(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "sum") == 0) {
        sum(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "calc") == 0) {
        calc(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "basename") == 0) {
        basename(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirname") == 0) {
        dirname(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirch") == 0) {
        dirch(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirwd") == 0) {
        dirwd(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirmk") == 0) {
        dirmk(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirrm") == 0) {
        dirrm(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "dirls") == 0) {
        dirls(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "rename") == 0) {
        rename_f(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "unlink") == 0) {
        unlink_f(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "remove") == 0) {
        remove_f(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "linkhard") == 0) {
        linkhard(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "linksoft") == 0) {
        linksoft(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "linkread") == 0) {
        linkread(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "linklist") == 0) {
        linklist(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "cpcat") == 0) {
        cpcat(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "pid") == 0) {
        pid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "ppid") == 0) {
        ppid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "uid") == 0) {
        uid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "euid") == 0) {
        euid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "gid") == 0) {
        gid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "egid") == 0) {
        egid();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "sysinfo") == 0) {
        sysinfo();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "proc") == 0) {
        proc(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "pids") == 0) {
        pids();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "pinfo") == 0) {
        pinfo();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "waitone") == 0) {
        waitone(tokens, argc);
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }else if (strcmp(tokens[0], "waitall") == 0) {
        waitall();
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    } else {
        fflush(stdin);
        int differ = fork();
        if (differ < 0) {
            status_i = errno;
            perror("fork");
        } else if (differ == 0) {
            fflush(stdin);
            char* temp[50];
            for (int i = 0; i < argc; i++) {
                temp[i] = tokens[i];
            }
            temp[argc] = NULL;
            execvp(tokens[0], temp);
            fflush(stdin);
            status_i = 127;
            perror("exec");
            exit(0);
        } else {
            int otrok;
            wait(&otrok);
            if (WIFEXITED(otrok)) {
                status_i = WEXITSTATUS(otrok);
            } else {
                status_i = errno;
                perror("exec");
            }
        }
        if(!diff) exit(status_i);
        if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
    }
}
void tokenize(char line[], int size) {
    char* tokens[50];
    if (debug_i) {
        printf("Input line: '%s'\n", line);
    }
    int token_count = 0;
    int index = 0;
    bool dob = false;
    for (int i = 0; i < size; i++) {
        if (dob) {
            if(line[i] == '"') {
                dob = false;
                line[i] = '\0';
            } else {
                continue;
            }
        }
        if (line[i] == ' ' && line[i+1] != ' ') {
            line[i] = '\0';
            if(line[index] != '\0') {
                tokens[token_count] = &line[index];
                if (debug_i) {
                    printf("Token %d: '%s'\n", token_count, tokens[token_count]);
                }
                token_count++;
            }
            index = i+1;
        } else if (line[i] == ' ') {
            line[i] = '\0';
            continue;
        }
        if (line[i] == '"') {
            index = i+1;
            dob = true;
        }
        if ((line[i] == '#' && i == 0) || line[i] == '#' && line[i-1] == '\0') {
            line[i] = '\0';
            break;
        }
    }
    if (line[index] != '\0') {
        tokens[token_count] = &line[index];
        if (debug_i) {
            printf("Token %d: '%s'\n", token_count, tokens[token_count]);
        }
        token_count++;
    }
    char* temp[2];
    bool vhod_lahko = true;
    bool izhod_lahko = true;
    bool back_lahko = true;
    bool vhod_je = false;
    bool izhod_je = false;
    bool back_je = false;
    int much = 0;
    for (int i = token_count-1; i >= token_count-3 && i >= 0; i--) {
                if (*tokens[i] == '<' && vhod_lahko) {
                    temp[0] = tokens[i]+1;
                    vhod_je = true;
                    much++;
                    break;
                } else if (*tokens[i] == '>' && izhod_lahko) {
                    temp[1] = tokens[i]+1;
                    izhod_je = true;
                    izhod_lahko = false;
                    back_lahko = false;
                    much++;
                } else if (*tokens[i] == '&' && *(tokens[i]+1) == '\0' && back_lahko) {
                    back_je = true;
                    back_lahko = false;
                    much++;
                } else {
                    break;
                }
    }
    if (debug_i) {
        if(vhod_je) {
            printf("Input redirect: '%s'\n", temp[0]);
        }
        if (izhod_je) {
            printf("Output redirect: '%s'\n", temp[1]);
        }
        if (back_je) {
            printf("Background: 1\n");
        }
    }
    int argc = token_count-much;
    int old_stdin = 0;
    int old_stdout = 0;
    fflush(stdout);
    if(vhod_je) {
        old_stdin = dup(STDIN_FILENO);
        int fd_in = open(temp[0], O_RDONLY);
        if (fd_in < 0) {
                status_i = errno;
                perror("open");
                return;
        }
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);
    }
    if (izhod_je) {
        old_stdout = dup(STDOUT_FILENO);
        int fd_out = open(temp[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd_out < 0) {
            status_i = errno;
            perror("open");
            return;
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }
    if (token_count > 0) {
        if (back_je) {
            fflush(stdin);
            diff = fork();
            if (diff < 0) {
                status_i = errno;
                perror("fork");
            } else if (diff == 0) {
                fflush(stdin);
                find_builtin(tokens, argc, diff, old_stdin, old_stdout);
            }
            if(old_stdin || old_stdout) switch_back(old_stdin, old_stdout);
        } else {
            find_builtin(tokens, argc, diff, old_stdin, old_stdout);
        }
    }
}
int main() {
    setup_sigchld_handler();
    int c;
    char a;
    char line[100];
    int token_count;
    while(fgets(line, sizeof(line), stdin) != NULL){
        int size = strlen(line);
        line[size-1] = '\0';
        fflush(stdout);
        tokenize(line, size);
    }
    return status_i;
}