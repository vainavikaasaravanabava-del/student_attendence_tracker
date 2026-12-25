#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_NAME "students.dat"

typedef struct {
    int roll;
    char name[50];
    int total;    /* classes held */
    int present;  /* classes attended */
} Student;

/* Reads a whole line and returns it as a number, or -1 if invalid */
int readInt(const char *prompt) {
    char line[64], extra;
    int n;
    printf("%s", prompt);
    if (!fgets(line, sizeof line, stdin)) exit(0);
    if (sscanf(line, "%d %c", &n, &extra) != 1) return -1;
    return n;
}

float percentage(Student s) {
    return s.total ? 100.0f * s.present / s.total : 0.0f;
}

/* Returns 1 if found; pos receives the record's position in the file */
int findStudent(FILE *fp, int roll, Student *s, long *pos) {
    rewind(fp);
    while (1) {
        long p = ftell(fp);
        if (fread(s, sizeof *s, 1, fp) != 1) return 0;
        if (s->roll == roll) {
            if (pos) *pos = p;
            return 1;
        }
    }
}

void addStudent(void) {
    Student s = {0}, temp;
    FILE *fp = fopen(FILE_NAME, "ab+");
    if (!fp) { printf("Cannot open file.\n"); return; }

    s.roll = readInt("Roll number: ");
    if (s.roll <= 0) {
        printf("Invalid roll number.\n");
    } else if (findStudent(fp, s.roll, &temp, NULL)) {
        printf("Roll number already exists.\n");
    } else {
        printf("Name: ");
        if (fgets(s.name, sizeof s.name, stdin))
            s.name[strcspn(s.name, "\n")] = '\0';
        fseek(fp, 0, SEEK_END);
        if (fwrite(&s, sizeof s, 1, fp) == 1) printf("Student added.\n");
        else printf("Write failed.\n");
    }
    fclose(fp);
}

void markAttendance(void) {
    Student s;
    int count = 0;
    FILE *fp = fopen(FILE_NAME, "rb+");
    if (!fp) { printf("No records yet.\n"); return; }

    while (fread(&s, sizeof s, 1, fp) == 1) {
        int ch;
        printf("%d - %s\n", s.roll, s.name);
        do {
            ch = readInt("  1 = Present, 0 = Absent: ");
        } while (ch != 0 && ch != 1);

        s.total++;
        s.present += ch;
        fseek(fp, -(long)sizeof s, SEEK_CUR);  /* go back and overwrite */
        fwrite(&s, sizeof s, 1, fp);
        fseek(fp, 0, SEEK_CUR);  /* required before reading again */
        count++;
    }
    fclose(fp);
    printf("Attendance marked for %d student(s).\n", count);
}

void printRow(Student s) {
    printf("%-6d %-20s %3d/%-3d %6.2f%%\n",
           s.roll, s.name, s.present, s.total, percentage(s));
}

/* mode 0 = everyone, mode 1 = below 75% only */
void report(int mode) {
    Student s;
    int shown = 0;
    FILE *fp = fopen(FILE_NAME, "rb");
    if (!fp) { printf("No records yet.\n"); return; }

    printf("\n%-6s %-20s %-7s %s\n", "Roll", "Name", "Present", "Percent");
    while (fread(&s, sizeof s, 1, fp) == 1) {
        if (mode == 0 || (s.total > 0 && percentage(s) < 75.0f)) {
            printRow(s);
            shown++;
        }
    }
    if (!shown) printf("Nothing to show.\n");
    fclose(fp);
}

void searchStudent(void) {
    Student s;
    FILE *fp = fopen(FILE_NAME, "rb");
    if (!fp) { printf("No records yet.\n"); return; }

    if (findStudent(fp, readInt("Roll number: "), &s, NULL)) printRow(s);
    else printf("Student not found.\n");
    fclose(fp);
}

void deleteStudent(void) {
    Student s;
    int roll, found = 0, ok = 1;
    FILE *fp = fopen(FILE_NAME, "rb"), *tmp;
    if (!fp) { printf("No records yet.\n"); return; }
    tmp = fopen("temp.dat", "wb");
    if (!tmp) { printf("Cannot create temp file.\n"); fclose(fp); return; }

    roll = readInt("Roll number to delete: ");
    while (fread(&s, sizeof s, 1, fp) == 1) {
        if (s.roll == roll) found = 1;
        else if (fwrite(&s, sizeof s, 1, tmp) != 1) ok = 0;
    }
    fclose(fp);
    if (fclose(tmp) != 0) ok = 0;

    if (found && ok) {
        remove(FILE_NAME);
        rename("temp.dat", FILE_NAME);
        printf("Student deleted.\n");
    } else {
        remove("temp.dat");
        printf(found ? "Delete failed.\n" : "Student not found.\n");
    }
}

int main(void) {
    while (1) {
        printf("\n--- Attendance Tracker ---\n"
               "1. Add student\n2. Mark attendance\n3. View all\n"
               "4. Search\n5. Below 75%%\n6. Delete student\n7. Exit\n");
        switch (readInt("Choice: ")) {
            case 1: addStudent(); break;
            case 2: markAttendance(); break;
            case 3: report(0); break;
            case 4: searchStudent(); break;
            case 5: report(1); break;
            case 6: deleteStudent(); break;
            case 7: return 0;
            default: printf("Invalid choice.\n");
        }
    }
}
