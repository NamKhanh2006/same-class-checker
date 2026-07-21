#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_NAME_LEN 256
#define MAX_PATH_LEN 1024
#define CLASSES_LIST_WIDTH 310

// Define ENABLE_VIRTUAL_TERMINAL_PROCESSING for printing text with colors (in case the user's compiler hasn't included it).
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

// Define colors for printed text.
// 1. Standard colors
#define RED     "\033[0;31m"
#define GREEN   "\033[0;32m"
#define YELLOW  "\033[0;33m"
#define BLUE    "\033[0;34m"
#define MAGENTA "\033[0;35m"
#define CYAN    "\033[0;36m"

// 2. Standard colors, bold font
#define B_RED     "\033[1;31m"
#define B_GREEN   "\033[1;32m"
#define B_YELLOW  "\033[1;33m"
#define B_BLUE    "\033[1;34m"
#define B_MAGENTA "\033[1;35m"
#define B_CYAN    "\033[1;36m"

// 3. Other options
#define RESET     "\033[0m"
#define BOLD      "\033[1m"
#define UNDERLINE "\033[4m"

void setup_console() {
    // 1. Force the console to use UTF-8 for Vietnamese
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // 2. Try to enable ANSI color support
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
}

typedef struct class_t{
    int class_code;
    int linked_class_code;
    char subject_code[11];
    char subject_name[MAX_NAME_LEN + 1];
    int day_of_week;
    int start_time_hour;
    int start_time_minute;
    int end_time_hour;
    int end_time_minute;
    char room[11];
} Class;

/* Use an array of pointers, each pointer pointing to the memory address storing the information about that class. All pointers
are initialized as NULL and are only set up if that class code is used (since it's unlikely we will use up all the possible
6-digit class codes). This approach helps save memory.*/
Class* master_classes_list[1000000] = {NULL};

// Skip Byte Order Mark characters.
void skip_bom(FILE *f){
    // Store the BOM characters.
    char bom[3];
    // Read the first 3 characters.
    if (fread(bom, 1, 3, f) == 3){
        // Check to see whether the first 3 characters match the BOM for UTF-8 encoding.
        if (bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF)
            // Success!
            return;
    }
    // Bring the file pointer back to the first position if no BOM characters were found.
    fseek(f, 0, SEEK_SET);
}

int load_csv(char *filename){
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    skip_bom(f);
    //char buffer[10001];
    char line[10001];
    int linecount = 0;  // Count the number of lines that have been read.
    // Skip the title line.
    fgets(line, sizeof(line), f);
    linecount++;
    // Skip the empty line under the title line.
    fgets(line, sizeof(line), f);
    linecount++;
    int headers_counted = 0;
    // A combination of variables to store the 0-based indexes of the columns containing relevant information.
    int class_code_col = 0;
    int linked_class_code_col = 0;
    int subject_code_col = 0;
    int subject_name_col = 0;
    int day_of_week_col = 0;
    int time_col = 0;
    int room_col = 0;
    /* This variable stores the 0-based index of the 'Weeks' column, which isn't yet included in the 'Class' struct but will
    help with parsing later, since it's the only column in the table that can have commas in its entries.*/
    int weeks_col = 0;
    // Store the number of fields we have read in a line (reset after reading each line).
    int fields_read = 0;
    // Start reading the table.
    while (fgets(line, sizeof(line), f)){
        line[strcspn(line, "\n")] = '\0';
        linecount++;
        fields_read = 0;
        // Inspect the header line if it hasn't been checked.
        if (headers_counted == 0){
            char *header;
            header = strtok(line, ",");
            fields_read++;
            if (strcmp(header, "Mã_lớp") == 0)
                class_code_col = fields_read - 1;
            else if (strcmp(header, "Mã_lớp_kèm") == 0)
                linked_class_code_col = fields_read - 1;
            else if (strcmp(header, "Mã_HP") == 0)
                subject_code_col = fields_read - 1;
            else if (strcmp(header, "Tên_HP") == 0)
                subject_name_col = fields_read - 1;
            else if (strcmp(header, "Thứ") == 0)
                day_of_week_col = fields_read - 1;
            else if (strcmp(header, "Thời_gian") == 0)
                time_col = fields_read - 1;
            else if (strcmp(header, "Tuần") == 0)
                weeks_col = fields_read - 1;
            else if (strcmp(header, "Phòng") == 0)
                room_col = fields_read - 1;
            while (header != NULL){
                header = strtok(NULL, ",");
                if (header == NULL)
                    break;
                fields_read++;
                if (strcmp(header, "Mã_lớp") == 0)
                    class_code_col = fields_read - 1;
                else if (strcmp(header, "Mã_lớp_kèm") == 0)
                    linked_class_code_col = fields_read - 1;
                else if (strcmp(header, "Mã_HP") == 0)
                    subject_code_col = fields_read - 1;
                else if (strcmp(header, "Tên_HP") == 0)
                    subject_name_col = fields_read - 1;
                else if (strcmp(header, "Thứ") == 0)
                    day_of_week_col = fields_read - 1;
                else if (strcmp(header, "Thời_gian") == 0)
                    time_col = fields_read - 1;
                else if (strcmp(header, "Tuần") == 0)
                    weeks_col = fields_read - 1;
                else if (strcmp(header, "Phòng") == 0)
                    room_col = fields_read - 1;
            }
            headers_counted = 1;
            continue;
        }
        // Read the records if the header line has been checked.
        char *token;
        int current_class_code;
        int current_linked_class_code;
        char current_subject_code[11];
        char current_subject_name[MAX_NAME_LEN + 1];
        int current_day_of_week;
        char current_time[11];
        char current_room[11];
        token = strtok(line, ",");
        fields_read++;
        while (token != NULL){
            if (fields_read - 1 == class_code_col)
                current_class_code = atoi(token);
            else if (fields_read - 1 == linked_class_code_col){
                if (strcmp(token, "NULL") == 0)
                    current_linked_class_code = -1;
                else
                    current_linked_class_code = atoi(token);
            }
            else if (fields_read - 1 == subject_code_col)
                strcpy(current_subject_code, token);
            else if (fields_read - 1 == subject_name_col)
                strcpy(current_subject_name, token);
            else if (fields_read - 1 == day_of_week_col)
                current_day_of_week = atoi(token);
            else if (fields_read - 1 == time_col)
                strcpy(current_time, token);
            else if (fields_read - 1 == room_col)
                strcpy(current_room, token);
            token = strtok(NULL, ",");
            /* Here, we check whether we have read through the 'Weeks' column. In the CSV file, there is a column called 'Weeks',
            storing information about the weeks students have to take a class (e.g. 25-32, 34-42 means from week 25 to week 32
            and from week 34 to week 42). It's the 16th column in the table and the only one that can have commas within itself.
            The next column is the 'Room' column, containing information about the room where the classes will be held, in the
            format "[Building Name]-[Room Number]" (e.g. "D9-501"). Building names in the CSV file are GUARANTEED to start with
            a letter, while, if we're still reading the 'Weeks' column, the first character in the token will be a DIGIT.*/
            if (fields_read - 1 == weeks_col){
                if (!isdigit(token[0]))
                    fields_read++;
            }
            else
                fields_read++;
        }
        // Copying information in once we have finished reading through all fields.
        int repeated_class = 0;
        if (master_classes_list[current_class_code] == NULL){
            master_classes_list[current_class_code] = malloc(sizeof(Class));
            //printf("Added new class: %d\n", current_class_code);
        }
        else{
            repeated_class = 1;
            //printf("Class %d already recorded.\n", current_class_code);
        }
        master_classes_list[current_class_code]->class_code = current_class_code;
        master_classes_list[current_class_code]->linked_class_code = current_linked_class_code;
        strcpy(master_classes_list[current_class_code]->subject_code, current_subject_code);
        strcpy(master_classes_list[current_class_code]->subject_name, current_subject_name);
        master_classes_list[current_class_code]->day_of_week = current_day_of_week;
        strcpy(master_classes_list[current_class_code]->room, current_room);
        int current_start_time_hour;
        int current_start_time_minute;
        int current_end_time_hour;
        int current_end_time_minute;
        sscanf(current_time, "%2d%2d-%2d%2d", &current_start_time_hour, &current_start_time_minute,
                                                &current_end_time_hour, &current_end_time_minute);
        if (repeated_class == 0){
            master_classes_list[current_class_code]->start_time_hour = current_start_time_hour;
            master_classes_list[current_class_code]->start_time_minute = current_start_time_minute;
            master_classes_list[current_class_code]->end_time_hour = current_end_time_hour;
            master_classes_list[current_class_code]->end_time_minute = current_end_time_minute;
        }
        else{
            if (master_classes_list[current_class_code]->start_time_hour > current_start_time_hour ||
                (master_classes_list[current_class_code]->start_time_hour == current_start_time_hour &&
                 master_classes_list[current_class_code]->start_time_minute > current_start_time_minute)){
                master_classes_list[current_class_code]->start_time_hour = current_start_time_hour;
                master_classes_list[current_class_code]->start_time_minute = current_start_time_minute;
            }
            if (master_classes_list[current_class_code]->end_time_hour < current_end_time_hour ||
                (master_classes_list[current_class_code]->end_time_hour == current_end_time_hour &&
                  master_classes_list[current_class_code]->end_time_minute < current_end_time_minute)){
                master_classes_list[current_class_code]->end_time_hour = current_end_time_hour;
                master_classes_list[current_class_code]->end_time_minute = current_end_time_minute;
            }
        }
    }
    fclose(f);

    /*printf("%d %d %d %d %d %d %d\n",
           class_code_col,
           linked_class_code_col,
           subject_code_col,
           subject_name_col,
           day_of_week_col,
           time_col,
           room_col);*/
    return linecount;
    //return 1;
}

typedef struct student_t{
    char name[MAX_NAME_LEN + 1];
    int classes; // The nunmber of classes the student signed up for
    int *classes_list; // A dynamic array storing the class codes a student enrolled in
    int capacity; // The capacity of the array (can be changed)
    struct student_t *next;
} Student;

Student *me = NULL;
Student *head = NULL; // The head of the singly linked list storing information about the user's friends

Student *newStudent(char *new_name,
                    int new_classes,
                    int *new_classes_list){
    Student *new_node = (Student*) malloc (sizeof(Student));
    if (new_node == NULL)
        return NULL;
    strncpy(new_node->name, new_name, MAX_NAME_LEN);
    new_node->name[MAX_NAME_LEN] = '\0';
    new_node->classes = new_classes;
    new_node->capacity = ((new_classes / 10) + 1) * 10; // Round up to the nearest multiple of 10 (e.g. 23 -> 30)
    new_node->classes_list = (int*) malloc (new_node->capacity * sizeof(int));
    if (new_node->classes_list == NULL){
        free(new_node);
        return NULL;
    }
    for (int i = 0; i < new_classes; i++)
        new_node->classes_list[i] = new_classes_list[i];
    new_node->next = NULL;
    return new_node;
}

Student *prepend(Student *head,
                char *new_name,
                int new_classes,
                int *new_classes_list){
    Student *new_node = newStudent(new_name, new_classes, new_classes_list);
    new_node->next = head;
    head = new_node;
    return head;
}

Student *search_by_name(Student *head, char *target_name){
    if (head == NULL)
        return NULL;
    Student *p = head;
    while (p != NULL){
        if (strcmp(p->name, target_name) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

int file_chosen = 0;

enum MenuOptions{
    OPT_CHOOSE_FILE = 1,
    OPT_VIEW_MY_CLASSES,
    OPT_MODIFY_MY_CLASSES,
    OPT_FIND_FRIEND,
    OPT_MODIFY_FRIEND_CLASSES,
    OPT_ADD_FRIEND,
    OPT_FIND_COMMON_CLASSES,
    OPT_EXIT
};

void print_options(){
    printf("Hãy chọn một trong những lựa chọn dưới đây:\n");
    int options = 1;
    // Option 1: Choose a file
    if (file_chosen == 0)
        printf("%d. Chọn file\n", options++);
    else
        printf("%d. Chọn file khác\n", options++);
    // Option 2: View my classes
    printf("%d. Xem các mã lớp của tôi\n", options++);
    // Option 3: Modify my classes
    printf("%d. Thêm/sửa các mã lớp của tôi\n", options++);
    // Option 4: Find a friend
    printf("%d. Tìm bạn của tôi\n", options++);
    // Option 5: Modify a friend's classes
    printf("%d. Thêm/sửa mã lớp của bạn bè\n", options++);
    // Option 6: Add a new friend
    printf("%d. Thêm bạn\n", options++);
    // Option 7: Find classes that I and a friend both attend
    printf("%d. Tìm mã lớp chung với bạn\n", options++);
    // Option 8: Exit
    printf("%d. Thoát\n", options++);
}

void print_home_ui(){
    printf(GREEN "KIỂM TRA LỚP CHUNG\n" RESET);
    print_options();
}

void choose_file(){
    printf("Hãy nhập đường dẫn đến file (lưu ý chương trình chỉ xử lý được file CSV):\n");
    char path[MAX_PATH_LEN + 1];
    fgets(path, sizeof(path), stdin);
    path[strcspn(path, "\n")] = '\0';
    int result = load_csv(path);
    while (result == -1){
        printf(RED "[!]" RESET " Không thể mở file. Vui lòng thử lại với một đường dẫn khác:\n");
        fgets(path, sizeof(path), stdin);
        path[strcspn(path, "\n")] = '\0';
        int result = load_csv(path);
    }
    printf(GREEN "[✓]" RESET "Đã tải thành công %d mã lớp.\n", result);
}

void view_my_classes(){
    if (me == NULL){
        printf("Bạn chưa thêm thông tin về bản thân.\n");
        return;
    }
    if (me->classes_list == NULL){
        printf("Bạn chưa đăng ký lớp học nào. Vui lòng thử lại sau.\n");
        return;
    }
    printf("Bạn đã đăng ký %d lớp:\n", me->classes);
    for (int i = 0; i < CLASSES_LIST_WIDTH; i++)
        printf("-");
    printf("\n");
    printf("|  Mã lớp  |");
    printf("  Mã HP   |");
    printf(" Tên HP");
    for (int i = 0; i < 249; i++)
        printf(" ");
    printf("|Thứ|");
    printf(" Thời gian |");
    printf("  Phòng   |\n");
    for (int i = 0; i < CLASSES_LIST_WIDTH; i++)
        printf("-");
    printf("\n");
    for (int i = 0; i < me->classes; i++){
        int code = me->classes_list[i];
        Class *curr_class = master_classes_list[code];
        printf("|%10d|%10s|%257s|%3d| %2d:%2d-%2d:%2d |%10s|\n",
               curr_class->class_code,
               curr_class->subject_code,
               curr_class->subject_name,
               curr_class->day_of_week,
               curr_class->start_time_hour,
               curr_class->start_time_minute,
               curr_class->start_time_minute,
               curr_class->end_time_hour,
               curr_class->end_time_minute,
               curr_class->room);
    }
}


int compare_codes(const void *a, const void *b){
    return (*(int*)a - *(int*)b);
}

int BinarySearch(int *arr, int left_bound, int right_bound, int target_val){
    int lb = left_bound, rb = right_bound;
    int mid;
    while (lb <= rb){
        mid = (lb + rb) / 2;
        if (arr[mid] == target_val)
            return mid;
        else if (arr[mid] > target_val)
            rb = mid - 1;
        else
            lb = mid + 1;
    }
    return -1;
}

/*
int check_linked_classes(Student *Student_A){
    int num_of_classes = Student_A->classes;
    int curr_class;
    int linked_class;
    for (int i = 0; i < num_of_classes; i++){
        curr_class = Student_A->classes_list[i];
        linked_class = master_classes_list[curr_class]->linked_class_code;
        if (linked_class != curr_class){
            int check = BinarySearch(Student_A->classes_list, 0, Student_A->classes, linked_class);
            if (check < 0)
                return 0;
        }
    }
    return 1;
}

int check_time_conflict(Student *Student_A){
    f
}
*/

int add_new_class(Student *Student_A, int new_class_code){
    // Check to see whether the student already has this class code. Return 1 if they already do.
    for (int i = 0; i < Student_A->classes; i++)
        if (Student_A->classes_list[i] == new_class_code)
            return 1;
    if (Student_A->classes == Student_A->capacity){
        Student_A->capacity += 10;
        int *new_list = realloc(Student_A->classes_list, Student_A->capacity * sizeof(int));
        if (new_list == NULL)
            return -1;
        Student_A->classes_list = new_list;
    }
    Student_A->classes_list[Student_A->classes++] = new_class_code;
    //qsort(Student_A->classes_list, classes, sizeof(int), compare_codes);
    return 0; // Return 0 if the insertion was successful
}

int edit_existing_class(Student *Student_A, int existing_class_code, int new_class_code){
    int check = 1;
    int position = 0;
    for (int i = 0; i < Student_A->classes; i++){
        if (Student_A->classes_list[i] == existing_class_code){
            check = 0;
            position = i;
            break;
        }
    }
    if (check == 1)
        return 1;
    Student_A->classes_list[position] = new_class_code;
    return 0;
}

int remove_class(Student *Student_A, int target_code){
    for (int i = 0; i < Student_A->classes; i++){
        if (Student_A->classes_list[i] == target_code){
            for (int j = i; j < Student_A->classes - 1; j++)
                    Student_A->classes_list[j] = Student_A->classes_list[j + 1];
            Student_A->classes--;
            return 0;
        }
    }
    return 1;
}

void handle_add_class_me(){
    int new_class_code;
    printf("Hãy nhập lần lượt các mã lớp bạn muốn thêm (ví dụ 123456). Nhập 0 để dừng.\n");
    while (scanf("%d", &new_class_code) == 1){
        if (new_class_code == 0)
            break;
        if (new_class_code < 100000 || new_class_code > 999999){
            printf("Mã lớp không hợp lệ.\n");
            continue;
        }
        if (master_classes_list[new_class_code] == NULL){
            printf("Mã lớp đã nhập không tồn tại.\n");
            continue;
        }
        int result = add_new_class(me, new_class_code);
        if (result == 0){
            printf(GREEN "✓" RESET "Đã thêm mã lớp %d thành công.\n", new_class_code);
        }
        else if (result == -1){
            printf(RED "[!]" RESET " Lỗi bộ nhớ. Vui lòng thử lại sau.\n");
        }
        else if (result == 1){
            printf(YELLOW "*" RESET " Mã lớp %d đã có trong danh sách.\n", new_class_code);
        }
    }
    while (getchar() != '\n');
    if (me->classes > 1)
        qsort(me->classes_list, me->classes, sizeof(int), compare_codes);
}

/*void handle_edit_class_me(){
    int existing_class_code;
    int new_class_code;
    printf("Hãy nhập lần lượt các mã lớp bạn muốn sửa (việc nhập liệu sẽ kết thúc khi giá trị nhập vào không hợp lệ):");
    while (scanf("%d", &new_class_code) == 1){
        if (new_class_code < 100000 || new_class_code > 999999){
            printf("Mã lớp không hợp lệ. Quá trình nhập liệu đã kết thúc.\n");
            return;
        }
        else if (master_classes_list[new_class_code] == NULL){
            printf("Mã lớp đã nhập không tồn tại.\n");
        }
        else{
            int result = add_new_class(me, new_class_code);
            if (result == 0){
                printf(GREEN "✓" RESET "Đã thêm mã lớp %d thành công.\n", new_class_code);
            }
            else if (result == -1){
                printf(RED "[!]" RESET " Lỗi bộ nhớ. Vui lòng thử lại sau.\n");
            }
            else if (result == 1){
                printf(YELLOW "*" RESET " Bạn đã đăng ký mã lớp %d.\n", new_class_code);
            }
        }
    }
}*/

void handle_remove_class_me(){
    int target_class_code;
    printf("Hãy nhập lần lượt các mã lớp bạn muốn xóa. Nhấn 0 để dừng.\n");
    while (scanf("%d", &target_class_code) == 1){
        if (target_class_code == 0)
            break;
        if (target_class_code < 100000 || target_class_code > 999999){
            printf("Mã lớp không hợp lệ.\n");
            continue;
        }
        if (master_classes_list[target_class_code] == NULL){
            printf("Mã lớp đã nhập không tồn tại.\n");
            continue;
        }
        int result = remove_class(me, target_class_code);
        if (result == 0)
            printf(GREEN "✓ " RESET "Đã xóa thành công mã lớp %d.\n", target_class_code);
        else if (result == 1)
            printf(YELLOW "* " RESET "Bạn chưa đăng ký mã lớp %d.\n", target_class_code);
    }
    while (getchar() != '\n');
    if (me->classes > 1)
        qsort(me->classes_list, me->classes, sizeof(int), compare_codes);
}

void modify_my_classes(){
    printf("Bạn muốn thêm mã lớp mới, đổi mã lớp đã có thành mã lớp khác, hay xóa mã lớp đã có?\n");
    printf("1. Thêm mã lớp mới\n");
    printf("2. Đổi mã lớp đã có\n");
    printf("3. Xóa mã lớp đã có\n");
    printf("4. Quay về màn hình chính\n");
    int modify_choice;
    while (1){
        if (scanf("%d", &modify_choice) != 1){
            while (getchar() != '\n');
            printf(RED "[!]" RESET "Lựa chọn của bạn không hợp lệ. Vui lòng thử lại.\n");
            continue;
        }
        while (getchar() != '\n');
        if (modify_choice == 1)
            handle_add_class_me();
        else if (modify_choice == 2)
            handle_edit_class_me();
    }
}

char path[MAX_PATH_LEN + 1];

// Reads the information about a student from a line in the file, with the format described in the load_data function below.
/*Student *readln(char *line){
    char student_name[MAX_NAME_LEN + 1];
    int student_classes;
    char buffer[MAX_NAME_LEN + 1];
    int words_count = 0;
    int offset = 0;
    int converted_value;
    while (sscanf(line, "%s", buffer) == 1){
        words_count++;
        if
    }
}*/

int execution_result = 0;

void load_data(){
    /*
    Load data from a text file generated by the program itself in the same folder from the last session, containing information
    about the path of the master class list CSV file, the user's name, the users's number of class codes, the user's class codes,
     and the same information about their friends in the format below:
    Line 1: The path to the master class list CSV file (will be left empty if unprovided)
    Line 2: The user's name (will be left empty if unprovided)
    Line 3: The user's number of class codes (will be 0 if the user hasn't added any classes)
    Line 4: The user's class codes, each separated by white spaces (will be left empty if the user hasn't added any classes)
    E.g.
    <Line 2> Random_User
    <Line 3> 1
    <Line 4> 123456
    Line 5: The number of the user's friends (we'll call this number k)
    (If k < 1, the file ends here)
    Line 6 to 5 + 3k: Information about the user's friends, each friend taking up 3 lines in the format below:
    <Name>
    <Number of class codes>
    <Class codes>
    E.g.
    Random_Friend
    2
    123456 987654
    */
    FILE *data = fopen("data.txt", "r");
    if (data == NULL)
        return;
    fgets(path, MAX_PATH_LEN, data);
    path[strcspn(path, "\n")] = '\0';
    char temp_name[MAX_NAME_LEN + 1];
    int temp_classes;
    int *temp_classes_list;
    int temp_capacity;
    temp_classes_list = NULL;
    fgets(temp_name, MAX_NAME_LEN, data);
    temp_name[strcspn(temp_name, "\n")] = '\0';
    fscanf(data, "%d", &temp_classes);
    while (fgetc(data) != '\n');
    if (temp_classes != 0){
        temp_capacity = (temp_classes / 10 + 1) * 10;
        temp_classes_list = (int*) malloc (temp_capacity * sizeof(int));
        if (temp_classes_list == NULL){
            execution_result = 1;
            return;
        }
        for (int i = 0; i < temp_classes; i++)
            fscanf(data, "%d", &temp_classes_list[i]);
    }
    else
        temp_classes_list = NULL;
    me = newStudent(temp_name, temp_classes, temp_classes_list);
    if (me == NULL)
        return;
    int num_friends;
    fscanf(data, "%d", &num_friends);
    while (fgetc(data) != '\n');
    if (num_friends < 1)
        return;
    for (int k = 0; k < num_friends; k++){
        fgets(temp_name, MAX_NAME_LEN, data);
        temp_name[strcspn(temp_name, "\n")] = '\0';
        fscanf(data, "%d", &temp_classes);
        while (fgetc(data) != '\n');
        if (temp_classes != 0){
            temp_capacity = (temp_classes / 10 + 1) * 10;
            temp_classes_list = (int*) malloc (temp_capacity * sizeof(int));
            if (temp_classes_list == NULL){
                execution_result = 1;
                return;
            }
            for (int i = 0; i < temp_classes; i++)
                fscanf(data, "%d", &temp_classes_list[i]);
        }
        else{
            temp_classes_list = NULL;
            fscanf(data, " ");
        }
        head = prepend(head, temp_name, temp_classes, temp_classes_list);
    }
}

int main() {
    setup_console();
    sprintf(path, "%s/Downloads/TKB20252-FULL(TKB20252).csv", getenv("USERPROFILE"));
    printf("%d\n", load_csv(path));
    /*
    // Test the load_csv function.
    int searchwhat;
    while (1){
        if (scanf("%d", &searchwhat) == 1){
            if (searchwhat <= 0)
                break;
            else
                if (master_classes_list[searchwhat] == NULL)
                    printf("Can't find class %d.\n", searchwhat);
                else{
                    printf("%d %d %s %s %d %d%d-%d%d %s\n",
                            master_classes_list[searchwhat]->class_code,
                            master_classes_list[searchwhat]->linked_class_code,
                            master_classes_list[searchwhat]->subject_code,
                            master_classes_list[searchwhat]->subject_name,
                            master_classes_list[searchwhat]->day_of_week,
                            master_classes_list[searchwhat]->start_time_hour,
                            master_classes_list[searchwhat]->start_time_minute,
                            master_classes_list[searchwhat]->end_time_hour,
                            master_classes_list[searchwhat]->end_time_minute,
                            master_classes_list[searchwhat]->room);
                }
        }
        else
            break;
    }
    */
    // Print out the home user interface
    int user_choice;
    while (1){
        system("cls");
        print_home_ui();
        if (scanf("%d", &user_choice) != 1){
            while (getchar() != '\n');
            printf(RED "[!]" RESET "Lựa chọn không hợp lệ. Vui lòng thử lại.\n");
        }
        while (getchar() != '\n');
        if (user_choice == OPT_EXIT){
            /*
            printf("Bạn có chắc muốn thoát?\n");
            printf("0. Quay ")
            */
            break;
        }
        if (user_choice == OPT_CHOOSE_FILE)
            choose_file();
        else if (user_choice == OPT_VIEW_MY_CLASSES)
            view_my_classes();
        else if (user_choice == OPT_MODIFY_MY_CLASSES)
            modify_my_classes();
        else
            break;
        printf("Bấm Enter để tiếp tục...");
        getchar();
    }
    return 0;
}
