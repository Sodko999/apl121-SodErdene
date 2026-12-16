// APL121 - Taxi Trip Management System
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <ctype.h>
#ifdef _WIN32
#include <direct.h>
#define makeDir() _mkdir("data")
#else
#include <sys/stat.h>
#define makeDir() mkdir("data", 0755)
#endif

#define MAX_TRIPS 100
#define FILE_NAME "data/trips.txt"

typedef struct {
    char driver[81];
    char date[11];
    double distance;
    double fare;
} Trip;

int readLine(const char *prompt, char *line);
int number(const char *text, double *value);
int readNumber(const char *prompt, int integer, double max, double *value);
int validDate(const char *date);
int readDate(char *date);
double calculateFare(double distance, int waitingTime, int isNight);
int addTrip(Trip *trip);
void printTrip(const Trip *trip);
void displayTrips(const Trip trips[], int count);
void searchDriver(const Trip trips[], int count);
void sortTrips(Trip trips[], int count);
double dailyIncome(const Trip trips[], int count, const char *date);
int loadData(Trip trips[]);
int saveData(const Trip trips[], int count);
int menu(void);

int main(void) {
    Trip trips[MAX_TRIPS];
    int count = loadData(trips);
    if (count < 0) {
        puts("Cannot read data/trips.txt. Check the file. No data overwritten.");
        return 1;
    }
    int choice;
    do {
        choice = menu();
        if (count == 0 && choice >= 2 && choice <= 5) {
            puts("No trips registered.");
            continue;
        }
        switch (choice) {
            case 1:
                if (count == MAX_TRIPS) puts("Trip storage is full!");
                else if (addTrip(&trips[count])) count++;
                break;
            case 2: displayTrips(trips, count); break;
            case 3: searchDriver(trips, count); break;
            case 4:
                sortTrips(trips, count);
                displayTrips(trips, count);
                break;
            case 5: {
                char date[11];
                if (readDate(date))
                    printf("Daily income: %.2f MNT\n", dailyIncome(trips, count, date));
                break;
            }
            case 0: break;
            default: puts("Invalid choice. Enter 0 to 5.");
        }
    } while (choice != 0);
    if (!saveData(trips, count)) return 1;
    puts("Goodbye!");
    return 0;
}

// Every input buffer passed here has room for 256 bytes.
int readLine(const char *prompt, char *line) {
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(line, 256, stdin)) return 0;
        if (!strchr(line, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            puts("Input too long.");
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        size_t n = strlen(line);
        while (n && isspace((unsigned char)line[n - 1])) line[--n] = '\0';
        if (n) return 1;
        puts("Please enter a value.");
    }
}

int number(const char *text, double *value) {
    char *end;
    errno = 0;
    double n = strtod(text, &end);
    if (end == text || *end || errno || !isfinite(n) || n < 0 || n > 1e12)
        return 0;
    *value = n;
    return 1;
}

int readNumber(const char *prompt, int integer, double max, double *value) {
    char line[256];
    while (readLine(prompt, line)) {
        if (number(line, value) && *value <= max &&
            (!integer || *value == (int)*value)) return 1;
        printf("Enter a %s from 0 to %.0f.\n", integer ? "whole number" : "number", max);
    }
    return 0;
}

int menu(void) {
    puts("\nTAXI TRIP MANAGEMENT SYSTEM\n1. Add Trip\n2. Display All Trips");
    puts("3. Search by Driver\n4. Sort by Income\n5. Calculate Daily Income\n0. Exit");
    char line[256];
    if (!readLine("Enter your choice: ", line)) return 0;
    if (strlen(line) == 1 && line[0] >= '0' && line[0] <= '5') return line[0] - '0';
    return -1;
}

int validDate(const char *date) {
    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') return 0;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i])) return 0;
    int y = atoi(date), m = atoi(date + 5), d = atoi(date + 8);
    int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)) days[2]++;
    return y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= days[m];
}

int readDate(char *date) {
    char line[256];
    while (readLine("Enter date (YYYY-MM-DD): ", line)) {
        if (validDate(line)) {
            strcpy(date, line);
            return 1;
        }
        puts("Invalid date.");
    }
    return 0;
}

// Reuse the fare rules from Assignment 1.
double calculateFare(double distance, int waitingTime, int isNight) {
    double totalFare = 2000 + distance * 1500 + waitingTime * 200.0;
    if (isNight) totalFare *= 1.20;
    return totalFare;
}

int addTrip(Trip *trip) {
    char line[256];
    do {
        if (!readLine("Enter driver name: ", line)) return 0;
        if (strlen(line) <= 80 && !strchr(line, '|')) break;
        puts("Use at most 80 bytes and no | character.");
    } while (1);
    strcpy(trip->driver, line);
    if (!readDate(trip->date)) return 0;
    if (!readNumber("Enter distance (km): ", 0, 1000000, &trip->distance)) return 0;
    for (;;) {
        if (!readLine("Enter fare (MNT) or type auto: ", line)) return 0;
        if (strcmp(line, "auto") == 0) {
            double minutes, night;
            if (!readNumber("Waiting time (minutes): ", 1, 1000000, &minutes)) return 0;
            if (!readNumber("Night (1 = Yes, 0 = No): ", 1, 1, &night)) return 0;
            trip->fare = calculateFare(trip->distance, (int)minutes, (int)night);
            break;
        }
        if (number(line, &trip->fare)) break;
        puts("Enter a nonnegative fare up to 1000000000000 or type auto.");
    }
    trip->fare = (long long)(trip->fare * 100 + 0.5) / 100.0;
    puts("Trip registered successfully!");
    printTrip(trip);
    return 1;
}

void printTrip(const Trip *trip) {
    printf("%s | %s | %.2f km | %.2f MNT\n",
           trip->driver, trip->date, trip->distance, trip->fare);
}

void displayTrips(const Trip trips[], int count) {
    for (int i = 0; i < count; i++) printTrip(&trips[i]);
}

void searchDriver(const Trip trips[], int count) {
    char name[256];
    if (!readLine("Enter driver name to search: ", name)) return;
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (strcmp(trips[i].driver, name) == 0) {
            printTrip(&trips[i]);
            found = 1;
        }
    }
    if (!found) puts("Driver not found.");
}

void sortTrips(Trip trips[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (trips[i].fare < trips[j].fare) {
                Trip temp = trips[i];
                trips[i] = trips[j];
                trips[j] = temp;
            }
        }
    }
    puts("Trips sorted by fare, highest first.");
}

// Each call examines one trip and passes a smaller count to the next call.
double dailyIncome(const Trip trips[], int count, const char *date) {
    if (count == 0) return 0;
    double income = dailyIncome(trips, count - 1, date);
    if (strcmp(trips[count - 1].date, date) == 0)
        income += trips[count - 1].fare;
    return income;
}

int loadData(Trip trips[]) {
    FILE *file = fopen(FILE_NAME, "r");
    if (!file) return errno == ENOENT ? 0 : -1;
    int count = 0;
    char line[256], km[32], money[32], extra;
    while (fscanf(file, "%255[^\n]", line) == 1) {
        int ch = fgetc(file);
        Trip t;
        if ((ch != '\n' && ch != EOF) || count == MAX_TRIPS ||
            sscanf(line, "%80[^|]|%10[^|]|%31[^|]|%31[^|]%c",
                   t.driver, t.date, km, money, &extra) != 4 ||
            !validDate(t.date) || !number(km, &t.distance) ||
            t.distance > 1000000 || !number(money, &t.fare)) {
            fclose(file);
            return -1;
        }
        trips[count++] = t;
    }
    int ok = feof(file) && !ferror(file);
    fclose(file);
    return ok ? count : -1;
}

int saveData(const Trip trips[], int count) {
    if (makeDir() != 0 && errno != EEXIST) {
        perror("Cannot create data folder");
        return 0;
    }
    FILE *file = fopen(FILE_NAME, "w");
    if (!file) {
        perror("Cannot save trips");
        return 0;
    }
    int ok = 1;
    for (int i = 0; i < count; i++) {
        const Trip *t = &trips[i];
        if (fprintf(file, "%s|%s|%.17g|%.2f\n", t->driver, t->date,
                    t->distance, t->fare) < 0) ok = 0;
    }
    if (fclose(file) != 0) ok = 0;
    if (!ok) puts("Error writing trips.");
    return ok;
}
