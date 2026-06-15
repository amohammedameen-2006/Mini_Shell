#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <conio.h>

#define MAX_LINE 2048
#define MAX_ARGS 64
#define MAX_ROWS 100
#define MAX_COLS 120

/* ================= PARSE ================= */
int parse(char *line, char *argv[]) {
    int count = 0;
    char *token = strtok(line, " ");
    while (token && count < MAX_ARGS - 1) {
        argv[count++] = token;
        token = strtok(NULL, " ");
    }
    argv[count] = NULL;
    return count;
}

/* ================= PATH ================= */
int findExecutable(char *cmd, char *fullpath) {
    char *path = getenv("PATH");
    if (!path) return 0;

    char temp[4096];
    strncpy(temp, path, sizeof(temp)-1);
    temp[sizeof(temp)-1] = '\0';

    char *dir = strtok(temp, ";");
    while (dir) {
        sprintf(fullpath, "%s\\%s.exe", dir, cmd);
        if (GetFileAttributesA(fullpath) != INVALID_FILE_ATTRIBUTES)
            return 1;
        dir = strtok(NULL, ";");
    }
    return 0;
}

/* ================= EXEC ================= */
void execute(char *argv[], HANDLE in, HANDLE out, int background) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in;
    si.hStdOutput = out;
    si.hStdError = out;

    ZeroMemory(&pi, sizeof(pi));

    char cmd[1024] = "";
    int i;
    for (i = 0; argv[i]; i++) {
        strcat(cmd, argv[i]);
        strcat(cmd, " ");
    }

    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        printf("Error (%lu)\n", GetLastError());
        return;
    }

    if (!background)
        WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

/* ================= BUILT-INS ================= */
void cmd_ls() {
    WIN32_FIND_DATA fd;
    HANDLE h = FindFirstFile("*", &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    do printf("%s\n", fd.cFileName);
    while (FindNextFile(h, &fd));

    FindClose(h);
}

void cmd_touch(char *f) { FILE *fp = fopen(f, "w"); if (fp) fclose(fp); }
void cmd_rm(char *f) { DeleteFileA(f); }

void cmd_date() {
    SYSTEMTIME t; GetLocalTime(&t);
    printf("%02d-%02d-%04d\n", t.wDay, t.wMonth, t.wYear);
}

void cmd_time() {
    SYSTEMTIME t; GetLocalTime(&t);
    printf("%02d:%02d:%02d\n", t.wHour, t.wMinute, t.wSecond);
}

void cmd_cal() {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    int y = t->tm_year + 1900;
    int m = t->tm_mon + 1;

    printf("Calendar %d-%02d\n", y, m);
    printf("Su Mo Tu We Th Fr Sa\n");

    struct tm first = {0};
    first.tm_year = t->tm_year;
    first.tm_mon = t->tm_mon;
    first.tm_mday = 1;
    mktime(&first);

    int start = first.tm_wday;
    int days = 31;

    int i;
    for (i = 0; i < start; i++) printf("   ");
    for (i = 1; i <= days; i++) {
        printf("%2d ", i);
        if ((i + start) % 7 == 0) printf("\n");
    }
    printf("\n");
}

/* ================= IMPROVED FULL-SCREEN EDITOR ================= */
void editor(char *filename) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);

    char buffer[MAX_ROWS][MAX_COLS];
    int row = 0, col = 0, total_rows = 1;
    int i, j;

    // Initialize buffer with spaces
    for (i = 0; i < MAX_ROWS; i++) {
        for (j = 0; j < MAX_COLS; j++) {
            buffer[i][j] = ' ';
        }
        buffer[i][MAX_COLS - 1] = '\0';
    }

    // Read existing file
    FILE *fp = fopen(filename, "r");
    if (fp) {
        total_rows = 0;
        char temp[MAX_COLS];
        while (fgets(temp, MAX_COLS, fp) && total_rows < MAX_ROWS) {
            temp[strcspn(temp, "\n")] = '\0';
            strncpy(buffer[total_rows], temp, MAX_COLS - 1);
            total_rows++;
        }
        fclose(fp);
        if (total_rows == 0) total_rows = 1;
    }

    system("cls");

    while (1) {
        // Display buffer
        COORD home = {0, 0};
        SetConsoleCursorPosition(h, home);

        for (i = 0; i < total_rows; i++) {
            printf("%-120s\n", buffer[i]);
        }

        printf("\n--- EDIT MODE --- (ESC=exit, Ctrl+S=save)\n");

        // Set cursor position
        COORD pos = {col, row};
        SetConsoleCursorPosition(h, pos);

        int ch = _getch();

        if (ch == 27) break; // ESC - Exit

        if (ch == 19) { // Ctrl+S - Save
            FILE *fp = fopen(filename, "w");
            if (fp) {
                for (i = 0; i < total_rows; i++) {
                    // Trim trailing spaces
                    int len = MAX_COLS - 1;
                    while (len > 0 && buffer[i][len-1] == ' ') len--;
                    if (len > 0) {
                        fprintf(fp, "%.*s\n", len, buffer[i]);
                    } else {
                        fprintf(fp, "\n");
                    }
                }
                fclose(fp);
                printf("\nSaved!");
                Sleep(500);
            }
            continue;
        }

        // Handle arrow keys
        if (ch == 224) {
            ch = _getch();
            if (ch == 72 && row > 0) row--; // Up
            else if (ch == 80 && row < total_rows - 1) row++; // Down
            else if (ch == 75 && col > 0) col--; // Left
            else if (ch == 77 && col < MAX_COLS - 1) col++; // Right
            continue;
        }

        // Backspace
        if (ch == 8) {
            if (col > 0) {
                col--;
                buffer[row][col] = ' ';
            }
            continue;
        }

        // Enter - New line
        if (ch == 13) {
            if (total_rows < MAX_ROWS - 1) {
                row++;
                col = 0;
                total_rows++;
                // Clear new line
                for (j = 0; j < MAX_COLS; j++) {
                    buffer[row][j] = ' ';
                }
            }
            continue;
        }

        // Regular characters
        if (ch >= 32 && ch <= 126) {
            if (col < MAX_COLS - 1) {
                buffer[row][col] = ch;
                col++;
            }
            continue;
        }
    }

    system("cls");
}

/* ================= COMPREHENSIVE HELP SYSTEM ================= */
void display_all_help() {
    system("cls");
    printf("\n");
    printf("??????????????????????????????????????????????????????????????????\n");
    printf("?             === TrueShell Pro - COMMAND REFERENCE ===          ?\n");
    printf("??????????????????????????????????????????????????????????????????\n\n");

    printf("? FILE & DIRECTORY OPERATIONS:\n");
    printf("  ?? ls                  ? List files and directories in current folder\n");
    printf("  ?? cd <folder>         ? Change to a directory (e.g., cd Desktop)\n");
    printf("  ?? cd ..               ? Go to parent directory\n");
    printf("  ?? pwd                 ? Print working directory (current path)\n");
    printf("  ?? mkdir <folder>      ? Create a new directory\n");
    printf("  ?? touch <file>        ? Create an empty file\n");
    printf("  ?? rm <file>           ? Delete a file\n");
    printf("  ?? edit <file>         ? Open built-in text editor for file\n\n");

    printf("? DATE & TIME:\n");
    printf("  ?? date                ? Display current date (DD-MM-YYYY)\n");
    printf("  ?? time                ? Display current time (HH:MM:SS)\n");
    printf("  ?? cal                 ? Display calendar for current month\n\n");

    printf("? BACKGROUND APPLICATIONS (append & to run in background):\n");
    printf("  ?? notepad &           ? Open Notepad text editor\n");
    printf("  ?? calc &              ? Open Windows Calculator\n");
    printf("  ?? explorer &          ? Open File Explorer\n");
    printf("  ?? wordpad &           ? Open WordPad (word processor)\n");
    printf("  ?? taskmgr &           ? Open Task Manager\n");
    printf("  ?? cmd &               ? Open Command Prompt\n");
    printf("  ?? powershell &        ? Open PowerShell\n");
    printf("  ?? snipping &          ? Open Snipping Tool\n");
    printf("  ?? perfmon &           ? Open Performance Monitor\n");
    printf("  ?? charmap &           ? Open Character Map\n");
    printf("  ?? winrar &            ? Open WinRAR (if installed)\n");
    printf("  ?? iexplore &          ? Open Internet Explorer\n\n");

    printf("? SHELL OPERATIONS:\n");
    printf("  ?? command &           ? Run command in background\n");
    printf("  ?? help                ? Display this help menu\n");
    printf("  ?? help <topic>        ? Get specific help (e.g., help file)\n");
    printf("  ?? exit                ? Close the shell\n\n");

    printf("? EXAMPLES:\n");
    printf("   ls                   ? Show all files\n");
    printf("   cd C:\\\\Users         ? Navigate to Users folder\n");
    printf("   edit notes.txt       ? Create/edit notes.txt\n");
    printf("   touch myfile.txt     ? Create empty file\n");
    printf("   mkdir myfolder       ? Create new folder\n");
    printf("   notepad &            ? Open Notepad (background)\n");
    printf("   taskmgr &            ? Open Task Manager\n");
    printf("   ls | find .exe       ? Find .exe files in current directory\n");
    printf("   date                 ? Show today's date\n");
    printf("   help file            ? Get file operations help\n\n");

    printf("????????????????????????????????????????????????????????????????\n");
    printf("Press any key to return to shell...");
    _getch();
    system("cls");
}

/* ================= SPECIFIC HELP TOPICS ================= */
void suggest(char *key) {
    printf("\n????????????????????????????????????????\n");
    printf("?   Suggestions for '%s':\n", key);
    printf("????????????????????????????????????????\n\n");

    if (!strcmp(key,"dir") || !strcmp(key,"ls")) {
        printf("  List current directory contents:\n");
        printf("   ls                 ? Basic directory listing\n");
        printf("   ls > files.txt     ? Save listing to file\n");
        printf("   ls | find txt      ? Find txt files\n");
    }
    else if (!strcmp(key,"cd")) {
        printf("  Navigate between directories:\n");
        printf("   cd folder          ? Go to subfolder\n");
        printf("   cd ..              ? Go to parent directory\n");
        printf("   cd C:\\\\Users       ? Go to absolute path\n");
        printf("   cd /               ? Go to root\n");
    }
    else if (!strcmp(key,"pwd")) {
        printf("  Print working directory:\n");
        printf("   pwd                ? Shows your current full path\n");
    }
    else if (!strcmp(key,"mkdir")) {
        printf("  Create new directories:\n");
        printf("   mkdir folder       ? Create folder\n");
        printf("   mkdir my_project   ? Create my_project folder\n");
    }
    else if (!strcmp(key,"date")) {
        printf("  Display current date:\n");
        printf("   date               ? Shows DD-MM-YYYY format\n");
    }
    else if (!strcmp(key,"time")) {
        printf("  Display current time:\n");
        printf("   time               ? Shows HH:MM:SS format\n");
    }
    else if (!strcmp(key,"file")) {
        printf("  File operations:\n");
        printf("   touch file.txt     ? Create empty file\n");
        printf("   rm file.txt        ? Delete file\n");
        printf("   edit file.txt      ? Edit file (built-in editor)\n");
        printf("   edit notes.md      ? Create/edit markdown file\n");
    }
    else if (!strcmp(key,"background")) {
        printf("  Run applications in background (add & at end):\n");
        printf("   notepad &          ? Text editor\n");
        printf("   calc &             ? Calculator\n");
        printf("   mspaint &          ? Paint drawing app\n");
        printf("   explorer &         ? File Explorer\n");
        printf("   wordpad &          ? Word processor\n");
        printf("   taskmgr &          ? Task Manager\n");
        printf("   cmd &              ? New Command Prompt\n");
        printf("   powershell &       ? PowerShell window\n");
        printf("   snipping &         ? Snipping Tool\n");
    }
    else if (!strcmp(key,"pipe")) {
        printf("  Pipe commands together:\n");
        printf("   ls | find txt      ? Filter by 'txt'\n");
        printf("   command | more     ? Paginate output\n");
    }
    else if (!strcmp(key,"edit")) {
        printf("  Built-in text editor:\n");
        printf("   edit file.txt      ? Open/create file\n");
        printf("   Arrow keys         ? Navigate\n");
        printf("   Type               ? Insert text\n");
        printf("   Backspace          ? Delete character\n");
        printf("   Enter              ? New line\n");
        printf("   Ctrl+S             ? Save file\n");
        printf("   ESC                ? Exit editor\n");
    }
    else {
        printf("  ? No suggestions found for '%s'\n", key);
        printf("  Type 'help' for all available commands\n");
    }
    printf("\n");
}

/* ================= MAIN ================= */
int main() {
    char line[MAX_LINE];
    char *argv[MAX_ARGS];
    char cwd[1024];

    printf("\n");
    printf("??????????????????????????????????????????\n");
    printf("?        === The Shell===     ?\n");
    printf("?   Type 'help' for command reference    ?\n");
    printf("??????????????????????????????????????????\n\n");

    while (1) {
        GetCurrentDirectoryA(sizeof(cwd), cwd);
        printf("%s> ", cwd);

        if (fgets(line, sizeof(line), stdin) == NULL)
            continue;

        line[strcspn(line, "\n")] = 0;

        if (!strlen(line)) continue;

        int background = 0;
        if (line[strlen(line)-1] == '&') {
            background = 1;
            line[strlen(line)-1] = '\0';
            // Remove trailing space
            while (strlen(line) > 0 && line[strlen(line)-1] == ' ') {
                line[strlen(line)-1] = '\0';
            }
        }

        /* PIPE */
        char *pipePos = strchr(line, '|');
        if (pipePos) {
            *pipePos = '\0';
            char *cmd1 = line;
            char *cmd2 = pipePos + 1;

            char *a1[MAX_ARGS], *a2[MAX_ARGS];
            parse(cmd1, a1);
            parse(cmd2, a2);

            HANDLE r,w;
            SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};

            if (!CreatePipe(&r,&w,&sa,0)) {
                printf("Pipe creation failed\n");
                continue;
            }

            execute(a1, GetStdHandle(STD_INPUT_HANDLE), w, 1);

            CloseHandle(w);

            execute(a2, r, GetStdHandle(STD_OUTPUT_HANDLE), 0);

            CloseHandle(r);
            continue;
        }

        parse(line, argv);

        if (!strcmp(argv[0],"exit")) break;

        // Full help menu
        if (!strcmp(argv[0],"help") && !argv[1]) {
            display_all_help();
            continue;
        }

        // Specific help topic
        if (!strcmp(argv[0],"help") && argv[1]) {
            suggest(argv[1]);
            continue;
        }

        if (!strcmp(argv[0],"cd")) { if(argv[1]) SetCurrentDirectoryA(argv[1]); continue; }
        if (!strcmp(argv[0],"pwd")) { printf("%s\n",cwd); continue; }
        if (!strcmp(argv[0],"ls")) { cmd_ls(); continue; }
        if (!strcmp(argv[0],"mkdir")) { if(argv[1]) CreateDirectoryA(argv[1],NULL); continue; }
        if (!strcmp(argv[0],"touch")) { if(argv[1]) cmd_touch(argv[1]); continue; }
        if (!strcmp(argv[0],"rm")) { if(argv[1]) cmd_rm(argv[1]); continue; }
        if (!strcmp(argv[0],"date")) { cmd_date(); continue; }
        if (!strcmp(argv[0],"time")) { cmd_time(); continue; }
        if (!strcmp(argv[0],"cal")) { cmd_cal(); continue; }
        if (!strcmp(argv[0],"edit") && argv[1]) { editor(argv[1]); continue; }

        char full[1024];
        if (!strchr(argv[0],'\\') && findExecutable(argv[0],full))
            argv[0]=full;

        execute(argv, GetStdHandle(STD_INPUT_HANDLE),
                     GetStdHandle(STD_OUTPUT_HANDLE),
                     background);
    }
    return 0;
}

