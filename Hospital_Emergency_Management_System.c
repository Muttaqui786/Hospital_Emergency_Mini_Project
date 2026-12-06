/*
 * Hospital Emergency Patient Management System
 * Data Structures Mini Project - SE Computer Engineering
 *
 * HOW IT WORKS
 *   waiting list = priority queue (sorted linked list)
 *                  most urgent patient is always at the FRONT
 *   treated list = stack (linked list)
 *                  last treated patient is on the TOP, so we can UNDO
 *   doctors      = a small array that remembers who each doctor is treating
 *
 * Severity : 1 = Critical, 2 = Serious, 3 = Moderate, 4 = Minor
 *            (smaller number = more urgent)
 * Disease  : 1 = Neurology, 2 = Cardiology, 3 = Orthopedics,
 *            4 = Pulmonology, 5 = Gastroenterology, 6 = General
 *
 * ORDER RULE (who is treated first)
 *   1. more urgent patient first
 *   2. same urgency -> the patient who arrived first
 *      (every patient gets an arrival number to remember this)
 */

#include <stdio.h>
#include <stdlib.h>

#define NUM_DOCTORS  3     /* doctors in the emergency ward */
#define NUM_DISEASES 6     /* disease types */

/* One patient. 'next' points to the next patient in the list. */
struct Patient 
{
    int id;
    char name[50];
    int age;
    int disease;       /* 1 to 6 */
    int severity;      /* 1 to 4 */
    int arrival;       /* 1 = first patient to arrive, 2 = second, ... */
    int doctor;        /* doctor who treated the patient, 0 = none yet */
    struct Patient *next;
};

struct Patient *waiting = NULL;    /* front of the priority queue */
struct Patient *treated = NULL;    /* top of the stack */
int arrivalCounter = 0;            /* counts how many patients have arrived */
int doctorPatient[NUM_DOCTORS];    /* patient ID of each doctor, 0 = doctor is free */


/* ================= small helper functions ================= */

/* Severity number -> word */
const char *severityName(int s) 
{
    if (s == 1) return "Critical";
    if (s == 2) return "Serious";
    if (s == 3) return "Moderate";
    return "Minor";
}

/* Disease number -> word */
const char *diseaseName(int d) 
{
    if (d == 1) return "Neurology";
    if (d == 2) return "Cardiology";
    if (d == 3) return "Orthopedics";
    if (d == 4) return "Pulmonology";
    if (d == 5) return "Gastroenterology";
    return "General";
}

/* Throw away everything left on the current input line (including Enter) */
void clearLine() 
{
    int ch;
    do 
    {
        ch = getchar();
    } while (ch != '\n' && ch != EOF);
}

/* Read a number. If the user types letters, show a message and ask again. */
int readInt(const char *message) 
{
    int value;
    int result;

    while (1) 
    {
        printf("%s", message);
        result = scanf("%d", &value);     /* result is 1 when a number was read */

        if (result == EOF) exit(0);       /* no more input, stop the program */

        clearLine();
        if (result == 1) return value;
        printf("  Invalid input! Please enter a number.\n");
    }
}

/* Read a name. It must not be blank and must have at most 49 characters. */
void readName(char *name) 
{
    int ch;
    int length;        /* how many characters were typed */
    int onlySpaces;    /* stays 1 if only spaces/tabs were typed */

    while (1) 
    {
        printf("Enter patient name: ");
        length = 0;
        onlySpaces = 1;

        /* read one character at a time until the Enter key */
        ch = getchar();
        while (ch != '\n') 
        {
            if (ch == EOF) exit(0);
            if (ch != ' ' && ch != '\t') onlySpaces = 0;
            if (length < 49) name[length] = ch;    /* keep only the first 49 */
            length++;                              /* but count all of them */
            ch = getchar();
        }

        if (onlySpaces == 1) 
        {
            printf("  Name cannot be blank.\n");
        } else if (length > 49) 
        {
            printf("  Name is too long (maximum 49 characters).\n");
        } else 
        {
            name[length] = '\0';                   /* mark the end of the name */
            return;
        }
    }
}

/* Find a patient in the waiting list by ID (NULL if not found) */
struct Patient *findInWaiting(int id) 
{
    struct Patient *p = waiting;
    while (p != NULL) 
    {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/* Find a patient in the treated stack by ID (NULL if not found) */
struct Patient *findInTreated(int id) 
{
    struct Patient *p = treated;
    while (p != NULL) 
    {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/* Is this ID already used by any patient? */
int idExists(int id) 
{
    if (findInWaiting(id) != NULL) return 1;
    if (findInTreated(id) != NULL) return 1;
    return 0;
}

/* Find a free doctor. Returns 0 to NUM_DOCTORS-1, or -1 if all are busy. */
int findFreeDoctor() 
{
    int i;
    for (i = 0; i < NUM_DOCTORS; i++) 
    {
        if (doctorPatient[i] == 0) return i;
    }
    return -1;
}

/* Delete every node of a list (done when the program ends) */
void freeList(struct Patient *head) 
{
    struct Patient *next;
    while (head != NULL) 
    {
        next = head->next;
        free(head);
        head = next;
    }
}


/* ================= priority queue operations ================= */

/* Should patient a be treated BEFORE patient b?  (1 = yes, 0 = no) */
int comesBefore(struct Patient *a, struct Patient *b) 
{
    if (a->severity < b->severity) return 1;      /* a is more urgent */
    if (a->severity > b->severity) return 0;      /* a is less urgent */
    return a->arrival < b->arrival;               /* same urgency: earlier arrival first */
}

/* Put a patient at the correct place in the waiting list */
void insertPatient(struct Patient *newNode) 
{
    struct Patient *p;

    /* Case 1: list is empty, or the new patient goes before the first one */
    if (waiting == NULL || comesBefore(newNode, waiting)) 
    {
        newNode->next = waiting;
        waiting = newNode;
        return;
    }

    /* Case 2: move forward until the next patient must come after the new one */
    p = waiting;
    while (p->next != NULL && !comesBefore(newNode, p->next)) 
    {
        p = p->next;
    }
    newNode->next = p->next;
    p->next = newNode;
}

/* Take a patient out of the waiting list (does not free it). NULL if not found. */
struct Patient *detachPatient(int id) 
{
    struct Patient *p = waiting;
    struct Patient *prev = NULL;

    while (p != NULL && p->id != id) 
    {
        prev = p;
        p = p->next;
    }
    if (p == NULL) return NULL;

    if (prev == NULL) waiting = p->next;     /* it was the first node */
    else prev->next = p->next;               /* it was a middle/last node */

    p->next = NULL;
    return p;
}


/* ================= menu operations ================= */

/* 1. Add a new patient */
void addPatient() 
{
    struct Patient *p = (struct Patient *)malloc(sizeof(struct Patient));
    if (p == NULL) 
    {
        printf("Memory not available!\n");
        return;
    }

    p->id = readInt("Enter patient ID: ");
    if (p->id <= 0) 
    {
        printf("  ID must be a positive number. Patient not added.\n");
        free(p);
        return;
    }
    if (idExists(p->id)) 
    {
        printf("  This ID already exists. Patient not added.\n");
        free(p);
        return;
    }

    readName(p->name);

    p->age = readInt("Enter age: ");
    if (p->age <= 0 || p->age > 120) 
    {
        printf("  Invalid age. Patient not added.\n");
        free(p);
        return;
    }

    p->disease = readInt("Enter disease type (1=Neurology 2=Cardiology 3=Orthopedics 4=Pulmonology 5=Gastroenterology 6=General): ");
    if (p->disease < 1 || p->disease > NUM_DISEASES) 
    {
        printf("  Disease type must be between 1 and %d. Patient not added.\n", NUM_DISEASES);
        free(p);
        return;
    }

    p->severity = readInt("Enter severity (1=Critical 2=Serious 3=Moderate 4=Minor): ");
    if (p->severity < 1 || p->severity > 4) 
    {
        printf("  Severity must be between 1 and 4. Patient not added.\n");
        free(p);
        return;
    }

    arrivalCounter++;
    p->arrival = arrivalCounter;
    p->doctor = 0;

    insertPatient(p);
    printf("  Patient %s added as %s case (%s).\n",
           p->name, severityName(p->severity), diseaseName(p->disease));
}

/* 2. Treat the most urgent patient (needs a free doctor) */
void treatNextPatient() 
{
    struct Patient *p;
    int d;

    if (waiting == NULL) 
    {
        printf("  No patients are waiting.\n");
        return;
    }

    d = findFreeDoctor();
    if (d == -1) 
    {
        printf("  All doctors are busy. Free a doctor first (option 9).\n");
        return;
    }

    p = waiting;               /* the front patient is the most urgent */
    waiting = waiting->next;   /* remove him from the waiting list */

    p->next = treated;         /* push him on top of the treated stack */
    treated = p;

    p->doctor = d + 1;         /* doctor numbers start from 1 */
    doctorPatient[d] = p->id;  /* this doctor is now busy */

    printf("  Now treating: ID %d, %s (%s, %s) with Doctor %d\n",
           p->id, p->name, severityName(p->severity), diseaseName(p->disease), p->doctor);
}

/* 3. Show all waiting patients in treatment order */
void displayWaiting() 
{
    struct Patient *p = waiting;
    int pos = 1;

    if (p == NULL) 
    {
        printf("  No patients are waiting.\n");
        return;
    }
    printf("\n  Pos  ID    Name                 Age  Disease          Severity\n");
    printf("  --------------------------------------------------------------\n");
    while (p != NULL) 
    {
        printf("  %-4d %-5d %-20s %-4d %-16s %s\n", pos, p->id, p->name, p->age,
               diseaseName(p->disease), severityName(p->severity));
        p = p->next;
        pos++;
    }
}

/* 4. Search a patient by ID (waiting or already treated) */
void searchPatient() 
{
    int id = readInt("Enter patient ID to search: ");
    struct Patient *p = waiting;
    int pos = 1;

    /* first look in the waiting list and count the position */
    while (p != NULL) 
    {
        if (p->id == id) 
        {
            printf("  Found: %s, age %d, %s, %s case, position %d in queue.\n",
                   p->name, p->age, diseaseName(p->disease), severityName(p->severity), pos);
            return;
        }
        p = p->next;
        pos++;
    }

    /* then look in the treated stack */
    p = findInTreated(id);
    if (p != NULL) 
    {
        printf("  Found: %s, age %d, %s, %s case, already treated by Doctor %d.\n",
               p->name, p->age, diseaseName(p->disease), severityName(p->severity), p->doctor);
        return;
    }

    printf("  Patient with ID %d is not in the system.\n", id);
}

/* 5. Remove a waiting patient (left the hospital / cancelled) */
void removePatient() 
{
    int id = readInt("Enter patient ID to remove: ");
    struct Patient *p = detachPatient(id);

    if (p == NULL) 
    {
        printf("  Patient with ID %d is not in the waiting list.\n", id);
        return;
    }
    printf("  Patient %s removed from the waiting list.\n", p->name);
    free(p);
}

/* 6. Show treated patients (latest treated first, like a stack) */
void displayTreated() 
{
    struct Patient *p = treated;

    if (p == NULL) 
    {
        printf("  No patient has been treated yet.\n");
        return;
    }
    printf("\n  ID    Name                 Age  Disease          Severity   Doctor  (latest treated first)\n");
    printf("  ------------------------------------------------------------------------\n");
    while (p != NULL) 
    {
        printf("  %-5d %-20s %-4d %-16s %-10s %d\n", p->id, p->name, p->age,
               diseaseName(p->disease), severityName(p->severity), p->doctor);
        p = p->next;
    }
}

/* 7. Undo the last treatment (pop from the stack, put back in the queue) */
void undoLastTreatment() 
{
    struct Patient *p;

    if (treated == NULL) 
    {
        printf("  Nothing to undo.\n");
        return;
    }

    p = treated;               /* top of the stack */
    treated = treated->next;   /* pop */

    /* if the doctor is still busy with this patient, make the doctor free */
    if (p->doctor != 0 && doctorPatient[p->doctor - 1] == p->id) 
    {
        doctorPatient[p->doctor - 1] = 0;
        printf("  Doctor %d is free again.\n", p->doctor);
    }
    p->doctor = 0;

    insertPatient(p);          /* back into the waiting list at the right place */
    printf("  Undo done: %s is back in the waiting list.\n", p->name);
}

/* 8. Change the severity of a waiting patient */
void updateSeverity() 
{
    int id = readInt("Enter patient ID to update: ");
    struct Patient *p = detachPatient(id);     /* take him out of the queue */
    int newSeverity;

    if (p == NULL) 
    {
        printf("  Patient with ID %d is not in the waiting list.\n", id);
        return;
    }

    newSeverity = readInt("Enter new severity (1=Critical 2=Serious 3=Moderate 4=Minor): ");
    if (newSeverity < 1 || newSeverity > 4) 
    {
        printf("  Severity must be between 1 and 4. No change made.\n");
        insertPatient(p);                      /* put him back at the same place */
        return;
    }

    p->severity = newSeverity;
    insertPatient(p);                          /* insert again at the new place */
    printf("  %s is now a %s case.\n", p->name, severityName(p->severity));
}

/* 9. Make a doctor free after he finishes with a patient */
void freeDoctor() 
{
    int d;

    printf("  Doctors are numbered 1 to %d.\n", NUM_DOCTORS);
    d = readInt("Enter doctor number: ");

    if (d < 1 || d > NUM_DOCTORS) 
    {
        printf("  Invalid doctor number.\n");
        return;
    }
    if (doctorPatient[d - 1] == 0) 
    {
        printf("  Doctor %d is already free.\n", d);
        return;
    }
    printf("  Doctor %d is now free (patient ID %d finished).\n", d, doctorPatient[d - 1]);
    doctorPatient[d - 1] = 0;
}

/* 10. Summary of the whole ward */
void showSummary() 
{
    int severityCount[5] = {0, 0, 0, 0, 0};          /* index 1 to 4 used */
    int diseaseCount[NUM_DISEASES + 1] = {0};        /* index 1 to 6 used */
    int totalWaiting = 0;
    int totalTreated = 0;
    int i;
    struct Patient *p;

    /* count the waiting patients */
    p = waiting;
    while (p != NULL) 
    {
        severityCount[p->severity]++;
        diseaseCount[p->disease]++;
        totalWaiting++;
        p = p->next;
    }

    /* count the treated patients */
    p = treated;
    while (p != NULL) 
    {
        totalTreated++;
        p = p->next;
    }

    printf("\n  ----- WARD SUMMARY -----\n");
    printf("  Waiting patients : %d\n", totalWaiting);
    printf("    Critical: %d   Serious: %d   Moderate: %d   Minor: %d\n",
           severityCount[1], severityCount[2], severityCount[3], severityCount[4]);

    printf("  Waiting by disease type:\n");
    for (i = 1; i <= NUM_DISEASES; i++) 
    {
        printf("    %-17s: %d\n", diseaseName(i), diseaseCount[i]);
    }

    printf("  Treated patients : %d\n", totalTreated);

    printf("  Doctors:\n");
    for (i = 0; i < NUM_DOCTORS; i++) 
    {
        if (doctorPatient[i] == 0) 
        {
            printf("    Doctor %d: free\n", i + 1);
        } else 
        {
            p = findInTreated(doctorPatient[i]);
            printf("    Doctor %d: busy with ID %d, %s (%s)\n",
                   i + 1, p->id, p->name, diseaseName(p->disease));
        }
    }
}

/* 11. Show only the waiting patients of one disease type */
void displayByDisease() 
{
    int d;
    int pos = 1;           /* position in the full waiting list */
    int found = 0;         /* 1 once at least one patient is printed */
    struct Patient *p = waiting;

    printf("  1=Neurology 2=Cardiology 3=Orthopedics 4=Pulmonology 5=Gastroenterology 6=General\n");
    d = readInt("Enter disease type: ");
    if (d < 1 || d > NUM_DISEASES) 
    {
        printf("  Disease type must be between 1 and %d.\n", NUM_DISEASES);
        return;
    }

    while (p != NULL) 
    {
        if (p->disease == d) 
        {
            if (found == 0) 
            {                      /* print the heading only once */
                printf("\n  Waiting %s patients:\n", diseaseName(d));
                printf("  Pos  ID    Name                 Age  Severity\n");
                printf("  ------------------------------------------------\n");
            }
            printf("  %-4d %-5d %-20s %-4d %s\n", pos, p->id, p->name, p->age,
                   severityName(p->severity));
            found = 1;
        }
        p = p->next;
        pos++;
    }

    if (found == 0) 
    {
        printf("  No waiting %s patients.\n", diseaseName(d));
    }
}


/* ================= main menu ================= */

int main() 
{
    int choice;

    do 
    {
        printf("\n===== HOSPITAL EMERGENCY SYSTEM =====\n");
        printf("1.  Add new patient\n");
        printf("2.  Treat next patient\n");
        printf("3.  Display waiting patients\n");
        printf("4.  Search patient by ID\n");
        printf("5.  Remove waiting patient\n");
        printf("6.  Display treated patients\n");
        printf("7.  Undo last treatment\n");
        printf("8.  Update severity of waiting patient\n");
        printf("9.  Free a doctor\n");
        printf("10. Ward summary\n");
        printf("11. Display waiting patients by disease type\n");
        printf("0.  Exit\n");
        choice = readInt("Enter your choice: ");

        switch (choice) 
        {
            case 1:  addPatient(); break;
            case 2:  treatNextPatient(); break;
            case 3:  displayWaiting(); break;
            case 4:  searchPatient(); break;
            case 5:  removePatient(); break;
            case 6:  displayTreated(); break;
            case 7:  undoLastTreatment(); break;
            case 8:  updateSeverity(); break;
            case 9:  freeDoctor(); break;
            case 10: showSummary(); break;
            case 11: displayByDisease(); break;
            case 0:  printf("Goodbye!\n"); break;
            default: printf("  Invalid choice! Try again.\n");
        }
    } while (choice != 0);

    /* give back all memory before the program ends */
    freeList(waiting);
    freeList(treated);

    return 0;
}
