#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ROOMS 5
#define MAX_SLOTS 9
#define DB_FILE "conference_db.txt"
#define USER_DB "users_db.txt"

struct RoomSlot {
  int isBooked;
  char bookedBy[50];
};

struct RoomSlot schedule[MAX_ROOMS][MAX_SLOTS];

void loadData() {
  FILE *fp = fopen(DB_FILE, "r");
  if (fp == NULL) {
    for (int r = 0; r < MAX_ROOMS; r++)
      for (int s = 0; s < MAX_SLOTS; s++) {
        schedule[r][s].isBooked = 0;
        memset(schedule[r][s].bookedBy, 0, 50);
      }
    return;
  }
  fread(schedule, sizeof(struct RoomSlot), MAX_ROOMS * MAX_SLOTS, fp);
  fclose(fp);
}

void saveData() {
  FILE *fp = fopen(DB_FILE, "w");
  if (fp) {
    fwrite(schedule, sizeof(struct RoomSlot), MAX_ROOMS * MAX_SLOTS, fp);
    fclose(fp);
  }
}

void printJsonString(const char *str) {
  printf("\"");
  while (*str) {
    if (*str == '"' || *str == '\\')
      printf("\\");
    printf("%c", *str);
    str++;
  }
  printf("\"");
}

int isSlotLockedByTime(int slot) {
  time_t t = time(NULL);
  struct tm *tm = localtime(&t);

  int current_hour = tm->tm_hour;
  int slot_hour = slot + 9;

  if (current_hour > slot_hour) {
    return 1;
  }
  return 0;
}

int handleAuth(char *user, char *pass, int is_register) {
  FILE *fp = fopen(USER_DB, "a+");
  if (!fp)
    return 0;

  char line[256];
  char f_user[50], f_pass[50];

  rewind(fp);
  while (fgets(line, sizeof(line), fp)) {
    if (sscanf(line, "%49[^,],%49s", f_user, f_pass) == 2) {
      if (strcmp(user, f_user) == 0) {
        fclose(fp);
        if (is_register)
          return 0;
        if (strcmp(pass, f_pass) == 0)
          return 1;
        return 0;
      }
    }
  }

  if (is_register) {
    fprintf(fp, "%s,%s\n", user, pass);
    fclose(fp);
    return 1;
  }

  fclose(fp);
  return 0;
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    printf("{\"status\": \"error\", \"message\": \"No action specified\"}\n");
    return 1;
  }

  char *action = argv[1];

  if (strcmp(action, "login") == 0 || strcmp(action, "register") == 0) {
    if (argc < 4) {
      printf("{\"status\": \"error\", \"message\": \"Missing credentials\"}\n");
      return 1;
    }
    int is_reg = (strcmp(action, "register") == 0) ? 1 : 0;
    if (handleAuth(argv[2], argv[3], is_reg)) {
      printf("{\"status\": \"success\", \"message\": \"Authentication "
             "successful\"}\n");
    } else {
      printf(
          "{\"status\": \"error\", \"message\": \"Authentication failed\"}\n");
    }
    return 0;
  }

  loadData();

  if (strcmp(action, "get_schedule") == 0) {
    printf("{\"rooms\": [");
    for (int r = 0; r < MAX_ROOMS; r++) {
      printf("[");
      for (int s = 0; s < MAX_SLOTS; s++) {
        int locked = isSlotLockedByTime(s);

        printf("{\"booked\": %s, \"locked\": %s, \"name\": ",
               schedule[r][s].isBooked ? "true" : "false",
               locked ? "true" : "false");

        if (schedule[r][s].isBooked) {
          printJsonString(schedule[r][s].bookedBy);
        } else {
          printf("\"\"");
        }
        printf("}");
        if (s < MAX_SLOTS - 1)
          printf(",");
      }
      printf("]");
      if (r < MAX_ROOMS - 1)
        printf(",");
    }
    printf("]}\n");
  }

  else if (strcmp(action, "book") == 0) {
    if (argc < 5) {
      printf("{\"status\": \"error\", \"message\": \"Missing arguments\"}\n");
      return 1;
    }
    int room = atoi(argv[2]);
    int slot = atoi(argv[3]);
    char *username = argv[4];

    if (room < 0 || room >= MAX_ROOMS || slot < 0 || slot >= MAX_SLOTS) {
      printf(
          "{\"status\": \"error\", \"message\": \"Invalid room or slot\"}\n");
    } else if (isSlotLockedByTime(slot)) {
      printf("{\"status\": \"error\", \"message\": \"Cannot book a time slot "
             "in the past\"}\n");
    } else if (schedule[room][slot].isBooked) {
      printf("{\"status\": \"error\", \"message\": \"Slot already booked\"}\n");
    } else {
      int has_active = 0;
      for (int r = 0; r < MAX_ROOMS; r++) {
        for (int s = 0; s < MAX_SLOTS; s++) {
          if (schedule[r][s].isBooked &&
              strncmp(schedule[r][s].bookedBy, username, 49) == 0 &&
              !isSlotLockedByTime(s)) {
            has_active = 1;
            break;
          }
        }
        if (has_active)
          break;
      }

      if (has_active) {
        printf("{\"status\": \"error\", \"message\": \"Booking failed: You "
               "already have an active booking across the schedule.\"}\n");
      } else {
        schedule[room][slot].isBooked = 1;
        strncpy(schedule[room][slot].bookedBy, username, 49);
        schedule[room][slot].bookedBy[49] = '\0';
        saveData();
        printf("{\"status\": \"success\", \"message\": \"Room booked "
               "successfully!\"}\n");
      }
    }
  }

  else if (strcmp(action, "cancel") == 0) {
    if (argc < 5) {
      printf("{\"status\": \"error\", \"message\": \"Missing arguments\"}\n");
      return 1;
    }
    int room = atoi(argv[2]);
    int slot = atoi(argv[3]);
    char *username = argv[4];

    if (room < 0 || room >= MAX_ROOMS || slot < 0 || slot >= MAX_SLOTS) {
      printf(
          "{\"status\": \"error\", \"message\": \"Invalid room or slot\"}\n");
    } else if (isSlotLockedByTime(slot)) {
      printf("{\"status\": \"error\", \"message\": \"Cannot cancel a past "
             "meeting\"}\n");
    } else if (!schedule[room][slot].isBooked) {
      printf("{\"status\": \"error\", \"message\": \"Slot is not booked\"}\n");
    } else if (strcmp(schedule[room][slot].bookedBy, username) != 0) {
      printf("{\"status\": \"error\", \"message\": \"Unauthorized: You did not "
             "book this room\"}\n");
    } else {
      schedule[room][slot].isBooked = 0;
      memset(schedule[room][slot].bookedBy, 0, 50);
      saveData();
      printf("{\"status\": \"success\", \"message\": \"Booking cancelled "
             "successfully!\"}\n");
    }
  }

  else {
    printf("{\"status\": \"error\", \"message\": \"Unknown action\"}\n");
  }

  return 0;
}