#include <stdio.h>
#include <string.h>

#define MAX_TRIPS 100
#define FILE_NAME "data/trips.txt"

typedef struct {
    char driver[81];
    char date[11];
    double distance;
    double fare;
} Trip;

int readText(const char *prompt, char text[], int size);
int readNumber(const char *prompt, double *value, int whole, int limit);
int readDate(char date[]);
int addTrip(Trip *trip);
double calculateFare(double distance, int minutes, int night);
void printTrip(Trip trip);
void searchDriver(Trip trips[], int count);
void sortTrips(Trip trips[], int count);
double dailyIncome(Trip trips[], int count, char date[]);
int loadData(Trip trips[]);
void saveData(Trip trips[], int count);

int main(void) {
    Trip trips[MAX_TRIPS];
    int count = loadData(trips);
    char date[11];
    double choice;
    if (count < 0) {
        printf("Check data/trips.txt. No records changed.\n");
        return 1;
    }
    do {
        printf("\n1. Add Trip\n2. Display All Trips\n3. Search by Driver\n");
        printf("4. Sort by Income\n5. Calculate Daily Income\n0. Exit\n");
        if (!readNumber("Enter your choice: ", &choice, 1, 5)) break;
        if (count == 0 && choice > 1) {
            printf("No trips registered.\n");
            continue;
        }
        switch ((int)choice) {
            case 1:
                if (count == MAX_TRIPS) printf("Trip storage is full!\n");
                else if (addTrip(&trips[count])) count++;
                break;
            case 2:
                for (int i = 0; i < count; i++) printTrip(trips[i]);
                break;
            case 3: searchDriver(trips, count); break;
            case 4: sortTrips(trips, count); break;
            case 5:
                if (readDate(date))
                    printf("Daily income: %.2f MNT\n", dailyIncome(trips, count, date));
                break;
        }
    } while (choice != 0);
    saveData(trips, count);
    return 0;
}

// Read one line. The file uses | to separate fields.
int readText(const char *prompt, char text[], int size) {
    char line[256];
    while (1) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) return 0;
        if (!strchr(line, '\n') && !feof(stdin)) {
            int ch;
            do { ch = getchar(); } while (ch != '\n' && ch != EOF);
        } else {
            line[strcspn(line, "\r\n")] = 0;
            if (strlen(line) < (size_t)size && !strchr(line, '|') &&
                strspn(line, " \t") < strlen(line)) {
                strcpy(text, line);
                return 1;
            }
        }
        printf("Invalid or too long. Try again.\n");
    }
}

// whole = 1 for whole numbers, 0 for decimals.
int readNumber(const char *prompt, double *value, int whole, int limit) {
    char line[32], extra;
    while (readText(prompt, line, sizeof(line))) {
        if (strspn(line, "0123456789.") == strlen(line) &&
            sscanf(line, "%lf%c", value, &extra) == 1 &&
            *value <= limit && (!whole || *value == (int)*value)) return 1;
        printf("Enter a valid number from 0 to %d.\n", limit);
    }
    return 0;
}

int readDate(char date[]) {
    int year, month, day;
    while (readText("Date (YYYY-MM-DD): ", date, 11)) {
        if (strlen(date) == 10 && date[4] == '-' && date[7] == '-' &&
            sscanf(date, "%4d-%2d-%2d", &year, &month, &day) == 3 &&
            strspn(date, "0123456789-") == 10 && year > 0 && month >= 1 && month <= 12 && day >= 1 && day <= 31) return 1;
        printf("Invalid date.\n");
    }
    return 0;
}

// Same fare rules as Assignment 1.
double calculateFare(double distance, int minutes, int night) {
    double fare = 2000 + distance * 1500 + minutes * 200;
    if (night == 1) fare *= 1.20;
    return fare;
}

// The pointer lets us fill one record in the original array.
int addTrip(Trip *trip) {
    double mode, minutes, night;
    if (!readText("Driver name: ", trip->driver, 81)) return 0;
    if (!readDate(trip->date)) return 0;
    if (!readNumber("Distance (km): ", &trip->distance, 0, 1000000)) return 0;
    if (!readNumber("Fare (0 = manual, 1 = calculate): ", &mode, 1, 1)) return 0;
    if (mode == 0) {
        if (!readNumber("Fare (MNT): ", &trip->fare, 0, 2000000000)) return 0;
    } else {
        if (!readNumber("Waiting minutes: ", &minutes, 1, 1000000)) return 0;
        if (!readNumber("Night (1 = yes, 0 = no): ", &night, 1, 1)) return 0;
        trip->fare = calculateFare(trip->distance, (int)minutes, (int)night);
    }
    printf("Trip registered successfully!\n");
    printTrip(*trip);
    return 1;
}

void printTrip(Trip trip) {
    printf("%s | %s | %.2f km | %.2f MNT\n",
           trip.driver, trip.date, trip.distance, trip.fare);
}

void searchDriver(Trip trips[], int count) {
    char name[81];
    int found = 0;
    if (!readText("Driver name: ", name, 81)) return;
    for (int i = 0; i < count; i++) {
        if (strcmp(trips[i].driver, name) == 0) {
            printTrip(trips[i]);
            found = 1;
        }
    }
    if (!found) printf("Driver not found.\n");
}

void sortTrips(Trip trips[], int count) {
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            if (trips[i].fare < trips[j].fare) {
                Trip temp = trips[i];
                trips[i] = trips[j];
                trips[j] = temp;
            }
        }
        printTrip(trips[i]);
    }
}

// Recursion stops when there are no more trips to check.
double dailyIncome(Trip trips[], int count, char date[]) {
    if (count == 0) return 0;
    double total = dailyIncome(trips, count - 1, date);
    if (strcmp(trips[count - 1].date, date) == 0)
        total += trips[count - 1].fare;
    return total;
}

int loadData(Trip trips[]) {
    FILE *file = fopen(FILE_NAME, "a+");
    if (!file) return -1;
    rewind(file);
    int count = 0;
    Trip t;
    int fields;
    while ((fields = fscanf(file, " %80[^|\n]|%10[^|\n]|%lf|%lf", t.driver, t.date,
                  &t.distance, &t.fare)) == 4) {
        if (count == MAX_TRIPS) {
            fclose(file);
            return -1;
        }
        trips[count++] = t;
    }
    int ok = fields == EOF && feof(file) && !ferror(file);
    fclose(file);
    return ok ? count : -1;
}

void saveData(Trip trips[], int count) {
    FILE *file = fopen(FILE_NAME, "w");
    if (!file) {
        printf("Cannot save trips. Check the data folder.\n");
        return;
    }
    for (int i = 0; i < count; i++) {
        Trip t = trips[i];
        fprintf(file, "%s|%s|%.17g|%.17g\n", t.driver, t.date, t.distance, t.fare);
    }
    int error = ferror(file);
    if (fclose(file) != 0 || error) printf("Save failed.\n");
    else printf("Trips saved. Goodbye!\n");
}
