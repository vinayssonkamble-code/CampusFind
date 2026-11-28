
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DATA_FILE "backend/c_engine/data/items.txt"
#define FOUND_DATA_FILE "backend/c_engine/data/found_items.txt"
#define CLAIM_DATA_FILE "backend/c_engine/data/claims.txt"
#define HISTORY_DATA_FILE "backend/c_engine/data/claim_history.txt"

struct Node {
    int id;
    char itemName[100];
    char location[100];
    struct Node *next;
};

struct ClaimNode {
    int claimId;
    int lostItemId;
    char studentName[100];
    struct ClaimNode *next;
};

struct HistoryNode {
    int claimId;
    int lostItemId;
    char studentName[100];
    struct HistoryNode *next;
};

// Lost and found linked lists
struct Node *lostHead = NULL;
struct Node *foundHead = NULL;

// Claim queue: FIFO
struct ClaimNode *claimFront = NULL;
struct ClaimNode *claimRear = NULL;

// Claim history stack: LIFO
struct HistoryNode *historyTop = NULL;


// -----------------------------------------
// LINKED LIST FUNCTIONS
// -----------------------------------------

int insertItem(struct Node **head, int id,
               const char name[], const char location[]) {

    struct Node *newNode = malloc(sizeof(struct Node));

    if (newNode == NULL) {
        printf("ERROR: Memory allocation failed!\n");
        return 0;
    }

    newNode->id = id;

    snprintf(newNode->itemName, sizeof(newNode->itemName), "%s", name);
    snprintf(newNode->location, sizeof(newNode->location), "%s", location);

    newNode->next = NULL;

    if (*head == NULL) {
        *head = newNode;
    } else {
        struct Node *temp = *head;

        while (temp->next != NULL) {
            temp = temp->next;
        }

        temp->next = newNode;
    }

    return 1;
}


int saveItem(const char *fileName, int id,
             const char name[], const char location[]) {

    FILE *file = fopen(fileName, "a");

    if (file == NULL) {
        printf("ERROR: Could not open data file!\n");
        return 0;
    }

    int result = fprintf(file, "%d|%s|%s\n", id, name, location);

    fclose(file);

    return result >= 0;
}


void loadItemsFromFile(const char *fileName,
                       struct Node **head) {

    FILE *file = fopen(fileName, "r");

    if (file == NULL) {
        return;
    }

    char line[250];

    while (fgets(line, sizeof(line), file)) {

        line[strcspn(line, "\r\n")] = '\0';

        char *first = strchr(line, '|');

        if (first == NULL) continue;

        *first = '\0';

        char *second = strchr(first + 1, '|');

        if (second == NULL) continue;

        *second = '\0';

        int id = atoi(line);
        char *name = first + 1;
        char *location = second + 1;

        if (id > 0 &&
            strlen(name) > 0 &&
            strlen(location) > 0 &&
            strlen(name) < 100 &&
            strlen(location) < 100) {

            if (!insertItem(head, id, name, location)) {
                break;
            }
        }
    }

    fclose(file);
}


void loadItems() {
    loadItemsFromFile(DATA_FILE, &lostHead);
    loadItemsFromFile(FOUND_DATA_FILE, &foundHead);
}


void displayItems(struct Node *head,
                  const char *heading,
                  const char *emptyMessage) {

    struct Node *temp = head;

    printf("\n===== %s =====\n", heading);

    if (head == NULL) {
        printf("%s\n", emptyMessage);
        return;
    }

    while (temp != NULL) {

        printf("ID: %d\n", temp->id);
        printf("Item: %s\n", temp->itemName);
        printf("Location: %s\n", temp->location);
        printf("----------------------\n");

        temp = temp->next;
    }
}


// -----------------------------------------
// SEARCH FUNCTIONS
// -----------------------------------------

int containsIgnoreCase(const char text[],
                       const char search[]) {

    int textLength = strlen(text);
    int searchLength = strlen(search);

    if (searchLength == 0) return 1;
    if (searchLength > textLength) return 0;

    for (int i = 0; i <= textLength - searchLength; i++) {

        int match = 1;

        for (int j = 0; j < searchLength; j++) {

            if (tolower((unsigned char)text[i + j]) !=
                tolower((unsigned char)search[j])) {

                match = 0;
                break;
            }
        }

        if (match) return 1;
    }

    return 0;
}


int equalIgnoreCase(const char first[],
                    const char second[]) {

    if (strlen(first) != strlen(second)) {
        return 0;
    }

    for (int i = 0; first[i] != '\0'; i++) {

        if (tolower((unsigned char)first[i]) !=
            tolower((unsigned char)second[i])) {

            return 0;
        }
    }

    return 1;
}


void searchItems(struct Node *head,
                 const char keyword[],
                 const char heading[]) {

    struct Node *temp = head;
    int found = 0;

    printf("\n===== %s =====\n", heading);

    while (temp != NULL) {

        if (containsIgnoreCase(temp->itemName, keyword) ||
            containsIgnoreCase(temp->location, keyword)) {

            printf("ID: %d\n", temp->id);
            printf("Item: %s\n", temp->itemName);
            printf("Location: %s\n", temp->location);
            printf("----------------------\n");

            found++;
        }

        temp = temp->next;
    }

    if (found == 0) {
        printf("No matching items found.\n");
    }

    printf("TOTAL_MATCHES:%d\n", found);
}


// -----------------------------------------
// LOST AND FOUND MATCHING
// -----------------------------------------

void matchLostAndFound() {

    struct Node *lost = lostHead;
    int totalMatches = 0;

    printf("\n===== CAMPUSFIND MATCHING RESULTS =====\n");

    if (lostHead == NULL || foundHead == NULL) {
        printf("Not enough lost or found records to compare.\n");
        printf("TOTAL_MATCHES:0\n");
        return;
    }

    while (lost != NULL) {

        struct Node *found = foundHead;

        while (found != NULL) {

            if (equalIgnoreCase(lost->itemName, found->itemName)) {

                totalMatches++;

                printf("\nPOSSIBLE MATCH #%d\n", totalMatches);

                printf("LOST_ID:%d\n", lost->id);
                printf("LOST_ITEM:%s\n", lost->itemName);
                printf("LOST_LOCATION:%s\n", lost->location);

                printf("FOUND_ID:%d\n", found->id);
                printf("FOUND_ITEM:%s\n", found->itemName);
                printf("FOUND_LOCATION:%s\n", found->location);

                if (equalIgnoreCase(lost->location, found->location)) {
                    printf("LOCATION_STATUS:SAME LOCATION\n");
                } else {
                    printf("LOCATION_STATUS:DIFFERENT LOCATIONS\n");
                }

                printf("----------------------\n");
            }

            found = found->next;
        }

        lost = lost->next;
    }

    if (totalMatches == 0) {
        printf("No possible matches found.\n");
    }

    printf("TOTAL_MATCHES:%d\n", totalMatches);
}


// -----------------------------------------
// CLAIM QUEUE FUNCTIONS
// -----------------------------------------

int enqueueClaimMemory(int claimId, int lostItemId,
                       const char studentName[]) {

    struct ClaimNode *newNode = malloc(sizeof(struct ClaimNode));

    if (newNode == NULL) {
        printf("ERROR: Claim memory allocation failed!\n");
        return 0;
    }

    newNode->claimId = claimId;
    newNode->lostItemId = lostItemId;

    snprintf(newNode->studentName, sizeof(newNode->studentName),
             "%s", studentName);

    newNode->next = NULL;

    if (claimRear == NULL) {
        claimFront = newNode;
        claimRear = newNode;
    } else {
        claimRear->next = newNode;
        claimRear = newNode;
    }

    return 1;
}


int saveClaim(int claimId, int lostItemId,
              const char studentName[]) {

    FILE *file = fopen(CLAIM_DATA_FILE, "a");

    if (file == NULL) {
        printf("ERROR: Could not open claims file!\n");
        return 0;
    }

    int result = fprintf(file, "%d|%d|%s\n",
                         claimId, lostItemId, studentName);

    fclose(file);

    return result >= 0;
}


void loadClaims() {

    FILE *file = fopen(CLAIM_DATA_FILE, "r");

    if (file == NULL) {
        return;
    }

    char line[250];

    while (fgets(line, sizeof(line), file)) {

        line[strcspn(line, "\r\n")] = '\0';

        char *first = strchr(line, '|');

        if (first == NULL) continue;

        *first = '\0';

        char *second = strchr(first + 1, '|');

        if (second == NULL) continue;

        *second = '\0';

        int claimId = atoi(line);
        int lostItemId = atoi(first + 1);
        char *studentName = second + 1;

        if (claimId > 0 &&
            lostItemId > 0 &&
            strlen(studentName) > 0 &&
            strlen(studentName) < 100) {

            if (!enqueueClaimMemory(claimId, lostItemId, studentName)) {
                break;
            }
        }
    }

    fclose(file);
}


int addClaim(int claimId, int lostItemId,
             const char studentName[]) {

    struct Node *temp = lostHead;
    int itemExists = 0;

    while (temp != NULL) {
        if (temp->id == lostItemId) {
            itemExists = 1;
            break;
        }
        temp = temp->next;
    }

    if (!itemExists) {
        printf("ERROR: Lost item ID does not exist!\n");
        return 0;
    }

    struct ClaimNode *newNode = malloc(sizeof(struct ClaimNode));

    if (newNode == NULL) {
        printf("ERROR: Memory allocation failed!\n");
        return 0;
    }

    newNode->claimId = claimId;
    newNode->lostItemId = lostItemId;

    snprintf(newNode->studentName, sizeof(newNode->studentName),
             "%s", studentName);

    newNode->next = NULL;

    if (!saveClaim(claimId, lostItemId, studentName)) {
        free(newNode);
        return 0;
    }

    if (claimRear == NULL) {
        claimFront = newNode;
        claimRear = newNode;
    } else {
        claimRear->next = newNode;
        claimRear = newNode;
    }

    printf("Claim added to queue successfully!\n");
    printf("CLAIM_ID:%d\n", claimId);

    return 1;
}


void displayClaims() {

    struct ClaimNode *temp = claimFront;
    int count = 0;

    printf("\n===== CAMPUSFIND PENDING CLAIMS =====\n");

    if (claimFront == NULL) {
        printf("No pending claims.\n");
        printf("TOTAL_CLAIMS:0\n");
        return;
    }

    while (temp != NULL) {

        printf("CLAIM_ID:%d\n", temp->claimId);
        printf("LOST_ITEM_ID:%d\n", temp->lostItemId);
        printf("STUDENT_NAME:%s\n", temp->studentName);
        printf("----------------------\n");

        count++;
        temp = temp->next;
    }

    printf("TOTAL_CLAIMS:%d\n", count);
}


// -----------------------------------------
// CLAIM HISTORY STACK FUNCTIONS
// -----------------------------------------

// Push a processed claim onto the stack
int pushHistory(int claimId, int lostItemId,
                const char studentName[]) {

    struct HistoryNode *newNode =
        malloc(sizeof(struct HistoryNode));

    if (newNode == NULL) {
        printf("ERROR: History memory allocation failed!\n");
        return 0;
    }

    newNode->claimId = claimId;
    newNode->lostItemId = lostItemId;

    snprintf(newNode->studentName, sizeof(newNode->studentName),
             "%s", studentName);

    // New node becomes the top of the stack
    newNode->next = historyTop;
    historyTop = newNode;

    return 1;
}


// Save processed claim permanently
int saveHistory(int claimId, int lostItemId,
                const char studentName[]) {

    FILE *file = fopen(HISTORY_DATA_FILE, "a");

    if (file == NULL) {
        printf("ERROR: Could not open claim history file!\n");
        return 0;
    }

    int result = fprintf(file, "%d|%d|%s\n",
                         claimId, lostItemId, studentName);

    fclose(file);

    return result >= 0;
}


// Load history from file into the stack
void loadHistory() {

    FILE *file = fopen(HISTORY_DATA_FILE, "r");

    if (file == NULL) {
        return;
    }

    char line[250];

    while (fgets(line, sizeof(line), file)) {

        line[strcspn(line, "\r\n")] = '\0';

        char *first = strchr(line, '|');

        if (first == NULL) continue;

        *first = '\0';

        char *second = strchr(first + 1, '|');

        if (second == NULL) continue;

        *second = '\0';

        int claimId = atoi(line);
        int lostItemId = atoi(first + 1);
        char *studentName = second + 1;

        if (claimId > 0 &&
            lostItemId > 0 &&
            strlen(studentName) > 0 &&
            strlen(studentName) < 100) {

            // Each new record is pushed on top.
            // Therefore, the newest record stays at the top.
            if (!pushHistory(claimId, lostItemId, studentName)) {
                break;
            }
        }
    }

    fclose(file);
}


// Display history from newest to oldest
void displayHistory() {

    struct HistoryNode *temp = historyTop;
    int count = 0;

    printf("\n===== CAMPUSFIND CLAIM HISTORY =====\n");

    if (historyTop == NULL) {
        printf("No processed claims in history.\n");
        printf("TOTAL_HISTORY:0\n");
        return;
    }

    while (temp != NULL) {

        printf("CLAIM_ID:%d\n", temp->claimId);
        printf("LOST_ITEM_ID:%d\n", temp->lostItemId);
        printf("STUDENT_NAME:%s\n", temp->studentName);
        printf("----------------------\n");

        count++;
        temp = temp->next;
    }

    printf("TOTAL_HISTORY:%d\n", count);
}


// -----------------------------------------
// PROCESS OLDEST CLAIM
// -----------------------------------------

void processNextClaim() {

    if (claimFront == NULL) {
        printf("No claims available to process.\n");
        return;
    }

    struct ClaimNode *oldest = claimFront;

    // Save the processed claim in the history file first
    if (!saveHistory(oldest->claimId,
                     oldest->lostItemId,
                     oldest->studentName)) {
        return;
    }

    // Push it onto the history stack
    if (!pushHistory(oldest->claimId,
                     oldest->lostItemId,
                     oldest->studentName)) {
        printf("ERROR: Could not add claim to history stack!\n");
        return;
    }

    // Rewrite pending claims file without the oldest claim
    FILE *file = fopen(CLAIM_DATA_FILE, "w");

    if (file == NULL) {
        printf("ERROR: Could not update claims file!\n");
        return;
    }

    struct ClaimNode *temp = claimFront->next;
    int writeSuccess = 1;

    while (temp != NULL) {

        if (fprintf(file, "%d|%d|%s\n",
                    temp->claimId,
                    temp->lostItemId,
                    temp->studentName) < 0) {

            writeSuccess = 0;
            break;
        }

        temp = temp->next;
    }

    if (fclose(file) != 0) {
        writeSuccess = 0;
    }

    if (!writeSuccess) {
        printf("ERROR: Could not save updated claims!\n");
        return;
    }

    // Remove the oldest claim from the queue
    claimFront = oldest->next;

    if (claimFront == NULL) {
        claimRear = NULL;
    }

    printf("\n===== CLAIM PROCESSED =====\n");
    printf("PROCESSED_CLAIM_ID:%d\n", oldest->claimId);
    printf("LOST_ITEM_ID:%d\n", oldest->lostItemId);
    printf("STUDENT_NAME:%s\n", oldest->studentName);
    printf("Claim added to history stack successfully!\n");
    printf("Claim removed from queue successfully!\n");

    free(oldest);
}


// -----------------------------------------
// MAIN FUNCTION
// -----------------------------------------

int main(int argc, char *argv[]) {

    loadItems();
    loadClaims();
    loadHistory();

    // Add lost or found item
    if (argc == 5 &&
        (strcmp(argv[1], "add") == 0 ||
         strcmp(argv[1], "add-found") == 0)) {

        int isFound = (strcmp(argv[1], "add-found") == 0);
        int id = atoi(argv[2]);

        if (id <= 0 ||
            strlen(argv[3]) == 0 ||
            strlen(argv[4]) == 0 ||
            strlen(argv[3]) >= 100 ||
            strlen(argv[4]) >= 100 ||
            strchr(argv[3], '|') != NULL ||
            strchr(argv[4], '|') != NULL) {

            printf("ERROR: Invalid item details!\n");
            return 1;
        }

        const char *fileName =
            isFound ? FOUND_DATA_FILE : DATA_FILE;

        struct Node **targetHead =
            isFound ? &foundHead : &lostHead;

        if (!saveItem(fileName, id, argv[3], argv[4])) {
            return 1;
        }

        if (!insertItem(targetHead, id, argv[3], argv[4])) {
            return 1;
        }

        printf("Item added successfully!\n");

        if (isFound) {
            displayItems(foundHead,
                         "CAMPUSFIND FOUND ITEMS",
                         "No found items recorded.");
        } else {
            displayItems(lostHead,
                         "CAMPUSFIND LOST ITEMS",
                         "No lost items found.");
        }
    }

    // Add claim to queue
    else if (argc == 5 &&
             strcmp(argv[1], "add-claim") == 0) {

        int claimId = atoi(argv[2]);
        int lostItemId = atoi(argv[3]);

        if (claimId <= 0 ||
            lostItemId <= 0 ||
            strlen(argv[4]) == 0 ||
            strlen(argv[4]) >= 100 ||
            strchr(argv[4], '|') != NULL) {

            printf("ERROR: Invalid claim details!\n");
            return 1;
        }

        addClaim(claimId, lostItemId, argv[4]);
    }

    // Display pending claims
    else if (argc == 2 &&
             strcmp(argv[1], "list-claims") == 0) {

        displayClaims();
    }

    // Process oldest claim
    else if (argc == 2 &&
             strcmp(argv[1], "process-claim") == 0) {

        processNextClaim();
    }

    // Display claim history
    else if (argc == 2 &&
             strcmp(argv[1], "list-history") == 0) {

        displayHistory();
    }

    // Search lost items
    else if (argc == 3 &&
             strcmp(argv[1], "search") == 0) {

        if (strlen(argv[2]) == 0 || strlen(argv[2]) >= 100) {
            printf("ERROR: Invalid search keyword!\n");
            return 1;
        }

        searchItems(lostHead, argv[2],
                    "CAMPUSFIND SEARCH RESULTS");
    }

    // Search found items
    else if (argc == 3 &&
             strcmp(argv[1], "search-found") == 0) {

        if (strlen(argv[2]) == 0 || strlen(argv[2]) >= 100) {
            printf("ERROR: Invalid search keyword!\n");
            return 1;
        }

        searchItems(foundHead, argv[2],
                    "CAMPUSFIND FOUND SEARCH RESULTS");
    }

    // Display found items
    else if (argc == 2 &&
             strcmp(argv[1], "list-found") == 0) {

        displayItems(foundHead,
                     "CAMPUSFIND FOUND ITEMS",
                     "No found items recorded.");
    }

    // Match lost and found items
    else if (argc == 2 &&
             strcmp(argv[1], "match") == 0) {

        matchLostAndFound();
    }

    // Display lost items by default
    else {

        displayItems(lostHead,
                     "CAMPUSFIND LOST ITEMS",
                     "No lost items found.");
    }

    return 0;
}
