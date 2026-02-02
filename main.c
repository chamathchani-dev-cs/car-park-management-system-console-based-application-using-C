
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

// Constants for vehicle types
#define MOTORCYCLE 0
#define THREEWHEELER 1
#define CAR 2
#define VAN 3
#define BUS 4
#define NUM_VEHICLE_TYPES 5

// Constants for customer types
#define DISABLED 0
#define VIP 1
#define STAFF 2
#define REGISTERED 3
#define GUEST 4
#define NUM_CUSTOMER_TYPES 5

// Maximum capacities for each vehicle type
const int MAX_CAPACITY[NUM_VEHICLE_TYPES] = {100, 75, 100, 50, 30};

// Percentage allocation for each customer type
const double ALLOCATION_PERCENT[NUM_CUSTOMER_TYPES] = {0.15, 0.10, 0.15, 0.25, 0.35};

// Pricing structure
const double FIRST_HOUR_FEE[NUM_VEHICLE_TYPES] = {20.0, 30.0, 40.0, 50.0, 80.0};
const double ADDITIONAL_HOUR_FEE[NUM_VEHICLE_TYPES] = {30.0, 40.0, 50.0, 60.0, 100.0};

// Discount percentages for each customer type
const double DISCOUNT_PERCENT[NUM_CUSTOMER_TYPES] = {0.60, 0.50, 0.80, 0.30, 0.00};

// Vehicle type names
const char* VEHICLE_TYPE_NAMES[NUM_VEHICLE_TYPES] = {
    "Motorcycle", "Three-Wheeler", "Car", "Van", "Bus"
};

// Customer type names
const char* CUSTOMER_TYPE_NAMES[NUM_CUSTOMER_TYPES] = {
    "Disabled", "VIP", "Staff", "Registered", "Guest"
};

// Short codes for display
const char CUSTOMER_TYPE_CODES[NUM_CUSTOMER_TYPES] = {'D', 'V', 'S', 'R', 'G'};
const char VEHICLE_TYPE_CODES[NUM_VEHICLE_TYPES] = {'M', 'T', 'C', 'V', 'B'};

// Structure to store parking record
typedef struct {
    char vehicleNumber[20];
    int vehicleType;
    int customerType;
    time_t entryTime;
    time_t exitTime;
    int isOccupied;
    int slotIndex;
} ParkingRecord;

// Structure to store statistics
typedef struct {
    int totalVehiclesEntered;
    int totalVehiclesExited;
    double totalRevenue;
    int vehicleTypeCount[NUM_VEHICLE_TYPES];
    int customerTypeCount[NUM_CUSTOMER_TYPES];
} Statistics;

// Global variables
ParkingRecord parkingSlots[NUM_VEHICLE_TYPES][100];
int allocatedSlots[NUM_VEHICLE_TYPES][NUM_CUSTOMER_TYPES];
Statistics stats = {0};

// Function prototypes
void initializeSystem();
void loadDataFromFile();
void saveDataToFile();
void displayMainMenu();
void checkAvailability();
void enterVehicle();
void exitVehicle();
void viewParkingSpace();
void viewStatistics();
void printBill(ParkingRecord *record, double totalCharge, double discount, double payable);
int findAvailableSlot(int vehicleType, int customerType);
int allocateSlot(int vehicleType, int customerType);
void calculateAllocation(int vehicleType);
double calculateFee(int vehicleType, time_t entry, time_t exit);
void formatDateTime(time_t time, char* buffer);
void clearInputBuffer();
int getVehicleTypeFromCode(char code);
int getCustomerTypeFromCode(char code);
void displayParkingSpaceForType(int vehicleType);

// Initialize the system
void initializeSystem() {
                                                                                         // Initialize all parking slots
    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        for (int j = 0; j < MAX_CAPACITY[i]; j++) {
            parkingSlots[i][j].isOccupied = 0;
            parkingSlots[i][j].vehicleNumber[0] = '\0';
            parkingSlots[i][j].slotIndex = j;
        }
        calculateAllocation(i);
    }

                                                                                            // Initialize statistics
    stats.totalVehiclesEntered = 0;
    stats.totalVehiclesExited = 0;
    stats.totalRevenue = 0.0;
    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        stats.vehicleTypeCount[i] = 0;
    }
    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        stats.customerTypeCount[i] = 0;
    }
}

// Calculate slot allocation for each customer type
void calculateAllocation(int vehicleType) {
    int total = MAX_CAPACITY[vehicleType];
    int allocated = 0;

    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        allocatedSlots[vehicleType][i] = (int)(total * ALLOCATION_PERCENT[i]);
        allocated += allocatedSlots[vehicleType][i];
    }

    // Assign remaining slots to GUEST
    if (allocated < total) {
        allocatedSlots[vehicleType][GUEST] += (total - allocated);
    }
}

// Get slot range start for a customer type
int getSlotRangeStart(int vehicleType, int customerType) {
    int start = 0;
    for (int i = 0; i < customerType; i++) {
        start += allocatedSlots[vehicleType][i];
    }
    return start;
}

// Get slot range end for a customer type
int getSlotRangeEnd(int vehicleType, int customerType) {
    int end = 0;
    for (int i = 0; i <= customerType; i++) {
        end += allocatedSlots[vehicleType][i];
    }
    return end - 1;
}

// Count occupied slots for a customer type
int countOccupiedSlots(int vehicleType, int customerType) {
    int start = getSlotRangeStart(vehicleType, customerType);
    int end = getSlotRangeEnd(vehicleType, customerType);
    int count = 0;

    for (int i = start; i <= end; i++) {
        if (parkingSlots[vehicleType][i].isOccupied) {
            count++;
        }
    }
    return count;
}

// Check if slot overflow is allowed
int canOverflow(int vehicleType, int targetCustomerType, int currentCustomerType) {
    // Disabled slots - overflow allowed if > 60% free
    if (targetCustomerType == DISABLED && currentCustomerType != DISABLED) {
        int total = allocatedSlots[vehicleType][DISABLED];
        int occupied = countOccupiedSlots(vehicleType, DISABLED);
        double freePercent = (double)(total - occupied) / total;
        return freePercent > 0.60;
    }

    // VIP slots - overflow allowed if > 50% free
    if (targetCustomerType == VIP && currentCustomerType != VIP) {
        int total = allocatedSlots[vehicleType][VIP];
        int occupied = countOccupiedSlots(vehicleType, VIP);
        double freePercent = (double)(total - occupied) / total;
        return freePercent > 0.50;
    }

    return 1; // Allow overflow for other types
}

                                                                                      // Find available slot following priority rules
int findAvailableSlot(int vehicleType, int customerType) {
                                                                                       // First try to allocate from own customer type range
    int start = getSlotRangeStart(vehicleType, customerType);
    int end = getSlotRangeEnd(vehicleType, customerType);

    for (int i = start; i <= end; i++) {
        if (!parkingSlots[vehicleType][i].isOccupied) {
            return i;
        }
    }

                                                                                        // If no slot found in own range, try other ranges based on priority
                                                                                     // Priority: Disabled > VIP > Staff > Registered > Guest
    int priority[NUM_CUSTOMER_TYPES] = {DISABLED, VIP, STAFF, REGISTERED, GUEST};

    for (int p = 0; p < NUM_CUSTOMER_TYPES; p++) {
        int targetType = priority[p];
        if (targetType == customerType) continue;                                  // Already checked

                                                                                                                  // Check if overflow is allowed
        if (!canOverflow(vehicleType, targetType, customerType)) {
            continue;
        }

        start = getSlotRangeStart(vehicleType, targetType);
        end = getSlotRangeEnd(vehicleType, targetType);

        for (int i = start; i <= end; i++) {
            if (!parkingSlots[vehicleType][i].isOccupied) {
                return i;
            }
        }
    }

    return -1;                                                                                  // No slot available
}

// Display main menu
void displayMainMenu() {
    printf("\n");
    printf("========================================\n");
    printf("   CAR PARK MANAGEMENT SYSTEM\n");
    printf("========================================\n");
    printf("(1) Check Availability\n");
    printf("(2) Enter Vehicle\n");
    printf("(3) Exit Vehicle\n");
    printf("(4) View Parking Space\n");
    printf("(5) View Statistics\n");
    printf("(6) Exit\n");
    printf("========================================\n");
    printf("Enter your choice: ");
}

// Check availability
void checkAvailability() {
    printf("\n========================================\n");
    printf("   PARKING AVAILABILITY\n");
    printf("========================================\n");

    for (int v = 0; v < NUM_VEHICLE_TYPES; v++) {
        int totalOccupied = 0;
        for (int i = 0; i < MAX_CAPACITY[v]; i++) {
            if (parkingSlots[v][i].isOccupied) {
                totalOccupied++;
            }
        }
        int available = MAX_CAPACITY[v] - totalOccupied;

        printf("\n%s:\n", VEHICLE_TYPE_NAMES[v]);
        printf("  Total Capacity: %d\n", MAX_CAPACITY[v]);
        printf("  Occupied: %d\n", totalOccupied);
        printf("  Available: %d\n", available);

        printf("  Customer Type Breakdown:\n");
        for (int c = 0; c < NUM_CUSTOMER_TYPES; c++) {
            int allocated = allocatedSlots[v][c];
            int occupied = countOccupiedSlots(v, c);
            int free = allocated - occupied;
            printf("    %s: %d allocated, %d occupied, %d free\n",
                   CUSTOMER_TYPE_NAMES[c], allocated, occupied, free);
        }
    }
    printf("========================================\n");
}

// Enter vehicle
void enterVehicle() {
    char vehicleNumber[20];
    char vehicleCode, customerCode;
    int vehicleType, customerType, slot;

    printf("\n========================================\n");
    printf("   ENTER VEHICLE\n");
    printf("========================================\n");

    printf("Vehicle Number: ");
    scanf("%s", vehicleNumber);
    clearInputBuffer();

    printf("Vehicle Type (M/T/C/V/B): ");
    scanf(" %c", &vehicleCode);
    clearInputBuffer();

    vehicleType = getVehicleTypeFromCode(toupper(vehicleCode));
    if (vehicleType == -1) {
        printf("Invalid vehicle type!\n");
        return;
    }

    printf("Customer Type (D/V/S/R/G): ");
    scanf(" %c", &customerCode);
    clearInputBuffer();

    customerType = getCustomerTypeFromCode(toupper(customerCode));
    if (customerType == -1) {
        printf("Invalid customer type!\n");
        return;
    }

    // Find available slot
    slot = findAvailableSlot(vehicleType, customerType);

    if (slot == -1) {
        printf("\nSorry! No parking space available for %s (%s)\n",
               VEHICLE_TYPE_NAMES[vehicleType], CUSTOMER_TYPE_NAMES[customerType]);
        return;
    }

    // Allocate the slot
    strcpy(parkingSlots[vehicleType][slot].vehicleNumber, vehicleNumber);
    parkingSlots[vehicleType][slot].vehicleType = vehicleType;
    parkingSlots[vehicleType][slot].customerType = customerType;
    parkingSlots[vehicleType][slot].entryTime = time(NULL);
    parkingSlots[vehicleType][slot].isOccupied = 1;

    // Update statistics
    stats.totalVehiclesEntered++;
    stats.vehicleTypeCount[vehicleType]++;
    stats.customerTypeCount[customerType]++;

    printf("\n--- Vehicle Entry Successful ---\n");
    printf("Vehicle Number: %s\n", vehicleNumber);
    printf("Vehicle Type: %s\n", VEHICLE_TYPE_NAMES[vehicleType]);
    printf("Customer Type: %s\n", CUSTOMER_TYPE_NAMES[customerType]);
    printf("Slot Number: %d\n", slot + 1);

    char timeBuffer[50];
    formatDateTime(parkingSlots[vehicleType][slot].entryTime, timeBuffer);
    printf("Entry Time: %s\n", timeBuffer);
    printf("========================================\n");
}

// Exit vehicle
void exitVehicle() {
    char vehicleNumber[20];
    int found = 0;
    int vehicleType = -1, slot = -1;

    printf("\n========================================\n");
    printf("   EXIT VEHICLE\n");
    printf("========================================\n");

    printf("Vehicle Number: ");
    scanf("%s", vehicleNumber);
    clearInputBuffer();

    // Search for the vehicle
    for (int v = 0; v < NUM_VEHICLE_TYPES && !found; v++) {
        for (int s = 0; s < MAX_CAPACITY[v]; s++) {
            if (parkingSlots[v][s].isOccupied &&
                strcmp(parkingSlots[v][s].vehicleNumber, vehicleNumber) == 0) {
                vehicleType = v;
                slot = s;
                found = 1;
                break;
            }
        }
    }

    if (!found) {
        printf("Vehicle not found in the parking lot!\n");
        return;
    }

    // Calculate fee
    time_t exitTime = time(NULL);
    parkingSlots[vehicleType][slot].exitTime = exitTime;

    double totalCharge = calculateFee(vehicleType,
                                      parkingSlots[vehicleType][slot].entryTime,
                                      exitTime);

    double discountPercent = DISCOUNT_PERCENT[parkingSlots[vehicleType][slot].customerType];
    double discount = totalCharge * discountPercent;
    double payable = totalCharge - discount;

    // Print bill
    printBill(&parkingSlots[vehicleType][slot], totalCharge, discount, payable);

    // Update statistics
    stats.totalVehiclesExited++;
    stats.totalRevenue += payable;

    // Free the slot
    parkingSlots[vehicleType][slot].isOccupied = 0;

    printf("\nVehicle exited successfully!\n");
    printf("========================================\n");
}

                                                                                                     // Calculate parking fee
double calculateFee(int vehicleType, time_t entry, time_t exit) {
    double hours = difftime(exit, entry) / 3600.0;

    if (hours <= 1.0) {
        return FIRST_HOUR_FEE[vehicleType];
    } else {
        int additionalHours = (int)(hours - 1.0);
        if (hours - 1.0 > additionalHours) {
            additionalHours++;                                                                       // Round up partial hours
        }
        return FIRST_HOUR_FEE[vehicleType] + (additionalHours * ADDITIONAL_HOUR_FEE[vehicleType]);
    }
}

// Print parking bill



void printBill(ParkingRecord *record, double totalCharge, double discount, double payable) {
    char entryBuffer[50], exitBuffer[50];

    formatDateTime(record->entryTime, entryBuffer);
    formatDateTime(record->exitTime, exitBuffer);

    double duration = difftime(record->exitTime, record->entryTime);
    int hours = (int)(duration / 3600);
    int minutes = (int)((duration - (hours * 3600)) / 60);

    printf("\n========================================\n");
    printf("         PARKING BILL\n");
    printf("========================================\n");
    printf("Vehicle Number    : %s\n", record->vehicleNumber);
    printf("Vehicle Type      : %s\n", VEHICLE_TYPE_NAMES[record->vehicleType]);
    printf("Customer Type     : %s\n", CUSTOMER_TYPE_NAMES[record->customerType]);
    printf("Entered Date&Time : %s\n", entryBuffer);
    printf("Exit Date&Time    : %s\n", exitBuffer);
    printf("Parking Duration  : %d hours %d minutes\n", hours, minutes);
    printf("Total Charge      : Rs %.2f\n", totalCharge);
    printf("Discount          : Rs %.2f\n", discount);
    printf("----------------------------------------\n");
    printf("Total Payable     : Rs %.2f\n", payable);
    printf("========================================\n");
}

// View parking space visualization
void viewParkingSpace() {
    printf("\n========================================\n");
    printf("   PARKING SPACE VISUALIZATION\n");
    printf("========================================\n");

    for (int v = 0; v < NUM_VEHICLE_TYPES; v++) {
        displayParkingSpaceForType(v);
    }

    printf("\nLegend:\n");
    printf("D=Disabled, V=VIP, S=Staff, R=Registered, G=Guest\n");
    printf("F=Free slot, Number after letter indicates occupied\n");
    printf("========================================\n");
}

// Display parking space for a vehicle type
void displayParkingSpaceForType(int vehicleType) {
    printf("\n%s:\n", VEHICLE_TYPE_NAMES[vehicleType]);
    printf("{ ");

    for (int c = 0; c < NUM_CUSTOMER_TYPES; c++) {
        int start = getSlotRangeStart(vehicleType, c);
        int end = getSlotRangeEnd(vehicleType, c);
        int occupied = 0;
        int free = 0;

        for (int i = start; i <= end; i++) {
            if (parkingSlots[vehicleType][i].isOccupied) {
                occupied++;
            } else {
                free++;
            }
        }

        // Display format: DD for occupied, FF for free
        for (int i = 0; i < occupied; i++) {
            printf("%c", CUSTOMER_TYPE_CODES[c]);
        }
        for (int i = 0; i < free; i++) {
            printf("F");
        }

        if (c < NUM_CUSTOMER_TYPES - 1) {
            printf(" | ");
        }
    }

    printf(" }\n");
}

// View statistics
void viewStatistics() {
    printf("\n========================================\n");
    printf("   PARKING STATISTICS\n");
    printf("========================================\n");

    printf("Total Vehicles Entered: %d\n", stats.totalVehiclesEntered);
    printf("Total Vehicles Exited: %d\n", stats.totalVehiclesExited);
    printf("Currently Parked: %d\n", stats.totalVehiclesEntered - stats.totalVehiclesExited);
    printf("Total Revenue: Rs %.2f\n", stats.totalRevenue);

    printf("\nVehicle Type Breakdown:\n");
    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        printf("  %s: %d\n", VEHICLE_TYPE_NAMES[i], stats.vehicleTypeCount[i]);
    }

    printf("\nCustomer Type Breakdown:\n");
    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        printf("  %s: %d\n", CUSTOMER_TYPE_NAMES[i], stats.customerTypeCount[i]);
    }

    printf("\nCurrent Occupancy by Vehicle Type:\n");
    for (int v = 0; v < NUM_VEHICLE_TYPES; v++) {
        int occupied = 0;
        for (int s = 0; s < MAX_CAPACITY[v]; s++) {
            if (parkingSlots[v][s].isOccupied) {
                occupied++;
            }
        }
        double occupancyRate = (double)occupied / MAX_CAPACITY[v] * 100;
        printf("  %s: %d/%d (%.1f%%)\n",
               VEHICLE_TYPE_NAMES[v], occupied, MAX_CAPACITY[v], occupancyRate);
    }

    printf("========================================\n");
}

// Format date and time
void formatDateTime(time_t time, char* buffer) {
    struct tm *tm_info = localtime(&time);
    strftime(buffer, 50, "%Y-%m-%d %H:%M:%S", tm_info);
}

// Clear input buffer
void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Get vehicle type from code
int getVehicleTypeFromCode(char code) {
    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        if (VEHICLE_TYPE_CODES[i] == code) {
            return i;
        }
    }
    return -1;
}

// Get customer type from code
int getCustomerTypeFromCode(char code) {
    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        if (CUSTOMER_TYPE_CODES[i] == code) {
            return i;
        }
    }
    return -1;
}

// Load data from file




void loadDataFromFile() {
    FILE *fp = fopen("parking_data.txt", "r");
    if (fp == NULL) {
        printf("No existing data found. Starting fresh.\n");
        return;
    }

                                                                            // Load statistics
    fscanf(fp, "%d %d %lf\n", &stats.totalVehiclesEntered,
           &stats.totalVehiclesExited, &stats.totalRevenue);

    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        fscanf(fp, "%d ", &stats.vehicleTypeCount[i]);
    }
    fscanf(fp, "\n");

    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        fscanf(fp, "%d ", &stats.customerTypeCount[i]);
    }
    fscanf(fp, "\n");

                                                                             // Load parking records
    for (int v = 0; v < NUM_VEHICLE_TYPES; v++) {
        for (int s = 0; s < MAX_CAPACITY[v]; s++) {
            long entryTime, exitTime;
            fscanf(fp, "%d %s %d %d %ld %ld\n",
                   &parkingSlots[v][s].isOccupied,
                   parkingSlots[v][s].vehicleNumber,
                   &parkingSlots[v][s].vehicleType,
                   &parkingSlots[v][s].customerType,
                   &entryTime,
                   &exitTime);
            parkingSlots[v][s].entryTime = (time_t)entryTime;
            parkingSlots[v][s].exitTime = (time_t)exitTime;
            parkingSlots[v][s].slotIndex = s;
        }
    }

    fclose(fp);
    printf("Data loaded successfully.\n");
}

                                                                                 // Save data to file
void saveDataToFile() {
    FILE *fp = fopen("parking_data.txt", "w");
    if (fp == NULL) {
        printf("Error: Could not save data to file.\n");
        return;
    }

                                                                                // Save statistics
    fprintf(fp, "%d %d %.2f\n", stats.totalVehiclesEntered,
            stats.totalVehiclesExited, stats.totalRevenue);

    for (int i = 0; i < NUM_VEHICLE_TYPES; i++) {
        fprintf(fp, "%d ", stats.vehicleTypeCount[i]);
    }
    fprintf(fp, "\n");

    for (int i = 0; i < NUM_CUSTOMER_TYPES; i++) {
        fprintf(fp, "%d ", stats.customerTypeCount[i]);
    }
    fprintf(fp, "\n");

                                                                                             // Save parking records
    for (int v = 0; v < NUM_VEHICLE_TYPES; v++) {
        for (int s = 0; s < MAX_CAPACITY[v]; s++) {
            fprintf(fp, "%d %s %d %d %ld %ld\n",
                    parkingSlots[v][s].isOccupied,
                    parkingSlots[v][s].vehicleNumber,
                    parkingSlots[v][s].vehicleType,
                    parkingSlots[v][s].customerType,
                    (long)parkingSlots[v][s].entryTime,
                    (long)parkingSlots[v][s].exitTime);
        }
    }

    fclose(fp);
    printf("Data saved successfully.\n");
}

// Main function
int main() {
    int choice;

    printf("========================================\n");
    printf("   CAR PARK MANAGEMENT SYSTEM\n");
    printf("========================================\n");
    printf("\nInitializing system...\n");

    initializeSystem();
    loadDataFromFile();

    printf("\nSystem ready!\n");

    while (1) {
        displayMainMenu();

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("Invalid input! Please enter a number.\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1:
                checkAvailability();
                break;
            case 2:
                enterVehicle();
                break;
            case 3:
                exitVehicle();
                break;
            case 4:
                viewParkingSpace();
                break;
            case 5:
                viewStatistics();
                break;
            case 6:
                printf("\nSaving data and exiting...\n");
                saveDataToFile();
                printf("Thank you for using the Car Park Management System!\n");
                return 0;
            default:
                printf("Invalid choice! Please try again.\n");
        }
    }

    return 0;
}
