#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <eventhandler.h>

#define HL_NUM "\033[1;36m"
#define RESET  "\033[0m"

typedef struct {
    int year;
    int month;
    int day;
} CalendarState;


eventmap events;
static inline bool is_leap_year(int year) {
    return ((year & 3) == 0 && (year % 100) != 0) || (year % 400 == 0);
}
static const char *WEEKDAYS[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};
static const char *MONTH_NAMES[] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
};

int get_days_in_month(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return days[month - 1];
}
//takes user year
void printCalendar(int year){
    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if(is_leap_year(year)){
        days_in_month[1] = 29;
    }
    for (int month = 1; month <= 12; month++) {
        printf("\n     %s %d\n", MONTH_NAMES[month - 1], year);
        printf("Su Mo Tu We Th Fr Sa\n");
        uint32_t first_day_key = key_from_ymd(year, month, 1);
        int wday = weekday_from_key(first_day_key);
        for (int i = 0; i < wday; i++) {
            printf("   ");
        }
        for (int day = 1; day <= days_in_month[month - 1]; day++) {
            printf("%2d ", day);
            
            // Wrap to a new line after Saturday (wday == 6)
            if (++wday == 7) {
                wday = 0;
                printf("\n");
            }
        }
        if (wday != 0) {
            printf("\n");
        }
    }
    
}
void printMonth(int year, int month){

    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if((is_leap_year) == 0){
        days_in_month[1] = 29;
    }
    printf("\n     %s %d\n", MONTH_NAMES[month - 1], year);
    printf("Su Mo Tu We Th Fr Sa\n");
    uint32_t first_day_key = key_from_ymd(year, month, 1);
    int wday = weekday_from_key(first_day_key);
    for (int i = 0; i < wday; i++) {
        printf("   ");
    }
    for (int day = 1; day <= days_in_month[month - 1]; day++) {
        Vector_event* vec = eventmap_get(&events,key_from_ymd(year - 1900, month, day));
        if(!vec || vec->length == 0){
            printf(RESET"%2d ", day);
        }else{
            printf(HL_NUM"%2d ", day);
            
        }
        

        // Wrap to a new line after Saturday (wday == 6)
        if (++wday == 7) {
            wday = 0;
            printf(RESET"\n");
        }
    }
    if (wday != 0) {
        printf(RESET"\n");
    }
}

void printDay(int year, int month, int day){
    Vector_event* vec = eventmap_get(&events,key_from_ymd(year - 1900, month, day));
    if(!vec || vec->length == 0){
        printf("Nothing planned.\n");
        return;
    }
    for(int i = 0; i < vec->length; i++){
        printf("%d\n", i + 1);
        print_event(&(vec->arr[i]));
    }
}
void print_help(void){
    printf("Commands:\n"
           "  sy <year>   - Switch year (e.g., sy 2027)\n"
           "  sm <month>  - Switch month (e.g., sm 12)\n"
           "  pd <day>    - Print day details & events (e.g., pd 15)\n"
           "  pm          - Print Current Month\n"
           "  dm          - Iterates through each day of the month. Press enter to advance.\n"
           "  ae          - Add event\n"
           "  nx / pv     - Next / previous month\n"
           "  hp          - Help\n"
           "  ex          - Exit\n");


}
void iterate_month_interactive(int year, int month) {
    int total_days = get_days_in_month(year, month);
    char line[32];
    char cmd[8];

    // Calculate weekday for day 1 once, then increment mod 7 each iteration
    int wday = weekday_from_key(key_from_ymd(year, month, 1));

    printf("\nStepping through %04d-%02d (Press Enter for next day, or type 'ex' to stop):\n",
           year, month);

    for (int day = 1; day <= total_days; day++) {

        printf("\n--- %04d-%02d-%02d (%s) ---\n", year, month, day, WEEKDAYS[wday]);
        // print_day_events(today_key);
        printDay(year,month,day);

        // Don't pause after the final day of the month finishes
        if (day == total_days) {
            printf("End of month reached.\n");
            break;
        }

        printf("[Enter = next | ex = exit] > ");
        if (!fgets(line, sizeof(line), stdin)) {
            break; // Handle Ctrl+D / EOF
        }

        // Check if the user typed "ex" (ignoring surrounding whitespace/newline)
        if (sscanf(line, "%7s", cmd) == 1 && strcmp(cmd, "ex") == 0) {
            printf("Stopped month iteration.\n");
            break;
        }

        wday = (wday + 1) % 7;
    }







}
static void trim_newline(char *str) {
    str[strcspn(str, "\r\n")] = '\0';
}
static time_t make_timestamp(int year, int month, int day, int hour, int min) {
    struct tm t = {
        .tm_year  = year - 1900,
        .tm_mon   = month - 1,
        .tm_mday  = day,
        .tm_hour  = hour,
        .tm_min   = min,
        .tm_sec   = 0,
        .tm_isdst = -1 // Let mktime() determine whether DST is active
    };
    return mktime(&t);
}


int add_event(int year, int month, event* out_event){
    char line[256];
    int max_days = get_days_in_month(year, month);
    int day = 0;
    while(true){
        printf("Start day (1-%d): ", max_days);
        if(!fgets(line, sizeof(line), stdin)){
            return false;
        }
        if(sscanf(line, "%d", &day) == 1 && day >= 1 && day <= max_days){
            break;
        }
        printf("Invalid day. Enter a number between 1 and %d.\n", max_days);
    }
    printf("%d\n", day);
    char name_buf[128];
    while(true){
        printf("Event name: ");
        if(!fgets(name_buf, sizeof(name_buf), stdin)){
            return false;
        }
        trim_newline(name_buf);
        if(name_buf[0] != '\0'){
            break;
        }
        printf("Name cannot be empty\n");
    }
    char desc_buf[256];
    printf("Description (optional): ");
    if(!fgets(desc_buf, sizeof(desc_buf), stdin)){
        return false;
    }
    trim_newline(desc_buf);
    int start_h = 0;
    int start_m = 0;
    while(true){
        printf("Start time (HH:MM, 24H): ");
        if(!fgets(line, sizeof(line), stdin)){
            return false;
        }
        if(sscanf(line, "%d:%d", &start_h, &start_m) == 2 && start_h >= 0 && start_h <= 23 && start_m >= 0 && start_m <= 59){
            printf("%d:%d\n", start_h, start_m);
            break;
        }
        printf("Invalid time. User HH:MM (24H)");
    }
    time_t start_ts = make_timestamp(year, month, day, start_h, start_m);
    time_t end_ts = 0;
    while(true){
        printf("End time (HH:MM or YYYY-MM-DD HH:MM): ");
        if(!fgets(line,sizeof(line), stdin)){
            return 0;
        }
        int end_y = year;
        int end_mo = month;
        int end_d = day;
        int end_h = 0;
        int end_m = 0;
        bool parsed = false;
        if (sscanf(line, "%d-%d-%d %d:%d", &end_y, &end_mo, &end_d, &end_h, &end_m) == 5) {
            if (end_mo >= 1 && end_mo <= 12 && end_d >= 1 && end_d <= get_days_in_month(end_y, end_mo) && end_h >= 0 && end_h <= 23 && end_m >= 0 && end_m <= 59){
                parsed = true;
            }
        }
        else if (sscanf(line, "%d:%d", &end_h, &end_m) == 2) {
            end_y = year;
            end_mo = month;
            end_d = day;
            if (end_h >= 0 && end_h <= 23 && end_m >= 0 && end_m <= 59) {
                parsed = true;
            }
        }
        if (!parsed) {
            printf("Invalid format. Enter HH:MM (e.g., 16:00) or YYYY-MM-DD HH:MM.\n");
            continue;
        }
        end_ts = make_timestamp(end_y, end_mo, end_d, end_h, end_m);
        if (end_ts >= start_ts) {
            break;
        }
        printf("End time cannot be earlier than start time.\n");
    }
    printf("%d\n", day);
    out_event->name = malloc(strlen(name_buf) + 1);
    out_event->description = malloc(strlen(desc_buf) + 1);
    if (!out_event->name || !out_event->description) {
        free(out_event->name);
        free(out_event->description);
        return 0;
    }
    strcpy(out_event->name, name_buf);
    strcpy(out_event->description, desc_buf);
    out_event->start = start_ts;
    out_event->end = end_ts;
    return day;
}




void run_Cli(CalendarState* state){
    char line[128];
    char cmd[8];
    int arg;
    print_help();
    while(true){
        printf("\n[%04d-%02d] > ", state->year, state->month);
        if (!fgets(line, sizeof(line), stdin)) {
            break; // Handle Ctrl+D / EOF cleanly
        }
        cmd[0] = '\0';
        int tokens = sscanf(line, "%7s %d", cmd, &arg);
        if (tokens < 1) {
            continue; // Empty line
        }
        if (strcmp(cmd, "ex") == 0) {
            break;
        } else if (strcmp(cmd, "hp") == 0) {
            print_help();
        } else if (strcmp(cmd, "sy") == 0) {
            if (tokens == 2 && arg >= 1900) {
                state->year = arg;
            } else {
                printf("Usage: sy <year> (e.g., sy 2026)\n");
            }
        } else if (strcmp(cmd, "sm") == 0) {
            if (tokens == 2 && arg >= 1 && arg <= 12) {
                state->month = arg;
            } else {
                printf("Usage: sm <1-12>\n");
            }
        } else if (strcmp(cmd, "pd") == 0) {
            if (tokens == 2 && arg >= 1 && arg <= 31) {
                state->day = arg;
                // print_day_events(state->year, state->month, state->day);
                printf("Showing events for %04d-%02d-%02d\n", state->year, state->month, state->day);
                printDay(state->year, state->month, state->day);
            } else {
                printf("Usage: pd <day>\n");
            }
        }else if (strcmp(cmd, "pm") == 0){
            printMonth(state->year,state->month);
        } else if (strcmp(cmd, "dm") == 0) {
            iterate_month_interactive(state->year, state->month);
        } else if (strcmp(cmd, "nx") == 0) {
            if (++state->month > 12) { state->month = 1; state->year++; }
        } else if (strcmp(cmd, "pv") == 0) {
            if (--state->month < 1) { state->month = 12; state->year--; }
        }else if (strcmp(cmd, "ae")== 0){
            event new_ev;
            int res = add_event(state->year, state->month, &new_ev);
            if(res != 0){
                printf("Added successfully\n");
                add_nocheck(&events, key_from_ymd(state->year - 1900, state->month, res), &new_ev);
            }else{
                printf("Creation failed\n");
            }
        } 
        else {
            printf("Unknown command '%s'. Type 'hp' for commands.\n", cmd);
        }











    }




}



int file_write(){
    FILE *fptr = fopen("localcal.ca", "wb");
    if(fptr == NULL){
        perror("Error opening file");
        return -1;
    }
    fwrite(&events.cap, sizeof(size_t), 1, fptr);
    fwrite(&events.len, sizeof(size_t), 1, fptr);
    for(size_t i = 0; i < events.cap; ++i){
        if(events.entries[i].state == CUTILS_HASHMAP_EMPTY || events.entries[i].state == CUTILS_HASHMAP_TOMBSTONE){
            continue;
        }
        eventmap_entry cur = events.entries[i];
        fwrite(&cur.key, sizeof(uint32_t), 1, fptr);
        fwrite(&cur.val.length, sizeof(size_t), 1, fptr);
        for(size_t j = 0; j < cur.val.length; ++j){
            const event* ev = &cur.val.arr[j];
            size_t len = strlen(ev->name);
            fwrite(&len, sizeof(size_t), 1, fptr);
            fwrite(ev->name, sizeof(char), len, fptr);
            len = strlen(ev->description);
            fwrite(&len, sizeof(size_t), 1, fptr);
            fwrite(ev->description,sizeof(char), len, fptr);
            fwrite(&ev->start, sizeof(time_t), 1, fptr);
            fwrite(&ev->end, sizeof(time_t), 1, fptr);
        }
    }
    return fclose(fptr);







}


int fileOpen(){
    FILE* fptr = fopen("localcal.ca", "rb");
    if(fptr == NULL){
        perror("Error opening file");
        return -1;
    }
    size_t cap = 0;
    if (fread(&cap, sizeof(size_t), 1, fptr) != 1) {
        fclose(fptr);
        return -1;
    }
    events = eventmap_init_size(cap);
    if(fread(&cap, sizeof(size_t), 1, fptr) != 1){
	return -1;
	}
    uint32_t key = 0;
    size_t elems = 0;
    for(size_t i = 0; i < cap; ++i){
        event ev = {0};
        if(fread(&key, sizeof(uint32_t), 1, fptr) != 1){
		return -1;
	}
        if(fread(&elems, sizeof(size_t), 1, fptr) != 1){
		return -1;
	}
        size_t len;
        for(size_t j = 0; j < elems; ++j){
            if(!fread(&len, sizeof(size_t), 1, fptr)){
		return -1;
	    }
            ev.name = malloc(sizeof(char) * (len + 1));
            if(len > 0){
                if(fread(ev.name, sizeof(char), len,fptr) != len){
			return -1;
		}
            }
            ev.name[len] = '\0';
            if(fread(&len, sizeof(size_t), 1, fptr) != 1){
		return -1;
		}
            ev.description = malloc(sizeof(char) * (len + 1));
            if(len > 0){
                if(fread(ev.description, sizeof(char), len, fptr) != len){
			return -1;
		}
                
            }
            ev.description[len] = '\0'; 
            if(fread(&ev.start, sizeof(time_t), 1, fptr) != 1){
		return -1;
		}
            if(fread(&ev.end, sizeof(time_t), 1, fptr) != 1){
		return -1;
		}
            add_nocheck(&events, key, &ev);
        }


    }
    return fclose(fptr);
}

void printJustToday(void){
	time_t now = time(NULL);
	struct tm* local = localtime(&now);
	if(fileOpen() == -1){
		printf("Calendar file not found :(");
		return;
	}
	printDay(local->tm_year + 1900, local->tm_mon, local->tm_mday);


}
int main(int argc, char const *argv[])
{
    if(argc >= 2){
        if(argc == 2){
            if(strcmp(argv[1], "today") == 0){
               printJustToday();   
            }
        }
        
        return 0;
    }
    if(fileOpen() == -1){
        events = eventmap_init();
    }
    printf("%d\n", events.cap);
    CalendarState state = {2013, 1, 1};
    
    run_Cli(&state);
    file_write();
    return 0;
}
