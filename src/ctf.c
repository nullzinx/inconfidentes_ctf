
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <ctype.h>

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define DIM "\033[2m"
#define REV "\033[7m"
#define C_RED "\033[1;31m"
#define C_GRN "\033[1;32m"
#define C_YEL "\033[1;33m"
#define C_CYN "\033[1;36m"
#define C_MAG "\033[1;35m"

#define KEY_SIZE 16
#define MAX_MESSAGES 11
#define MAX_MESSAGE_SIZE 512
#define STATE_FILE ".ctf.state"

static int tui_on = 0;
static int rows = 24;
static int cols = 80;

static const unsigned char PASS_ENC[] = {
    0x5e, 0x42, 0x4f, 0x58, 0x4f, 0x0a, 0x43, 0x59,
    0x0a, 0x44, 0x45, 0x0a, 0x4d, 0x45, 0x4e, 0x0a,
    0x48, 0x5f, 0x5e, 0x0a, 0x46, 0x4b, 0x43, 0x44,
    0x0a, 0x43, 0x5d, 0x4b, 0x4d, 0x5f, 0x58, 0x4b,
    0x06, 0x4b, 0x44, 0x4e, 0x0a, 0x5d, 0x43, 0x58,
    0x4f, 0x4e, 0x0a, 0x43, 0x59, 0x0a, 0x53, 0x45,
    0x5f, 0x58, 0x0a, 0x5e, 0x58, 0x5f, 0x4f, 0x0a,
    0x46, 0x4b, 0x44, 0x4e
};

static const unsigned char FLAG_KEY[] =
    "456aa341739f151cc39c87c5ea627a441ceb9567dc31d3a537e2363c90b6da50";

struct line {
    const char *stamp;
    int who;
    const char *text;
};

static const char *NAMES[] = {
    "King Jose I",
    "Marquis of Pombal",
    "Portuguese Noble"
};

static const char *COLORS[] = {
    C_RED,
    C_CYN,
    C_YEL
};

static const struct line CHAT[] = {
    {"10/01/1789 - 08:00", 0, "Gentlemen, I have received news that gold collection in Minas Gerais is below expectations. How shall we justify this to the Crown?"},
    {"10/01/1789 - 08:15", 1, "Your Majesty, we must maintain the annual collection target of 100 arrobas of gold."},
    {"10/01/1789 - 08:30", 2, "What if the inhabitants of Minas Gerais cannot pay the required amount?"},
    {"10/01/1789 - 08:45", 0, "In that case, the Derrama shall be enforced. I will not allow the Crown to lose its wealth!"},
    {"10/01/1789 - 09:00", 2, "Your Majesty, the colonists are already dissatisfied with so many taxes. Forced collection could provoke revolts."},
    {"10/01/1789 - 09:20", 1, "Dissatisfaction is growing in Minas Gerais. Some inhabitants are beginning to question Portuguese rule."},
    {"10/01/1789 - 09:40", 0, "Portugal will not tolerate disobedience! The gold of Minas must continue supporting the interests of the Crown."},
    {"10/01/1789 - 10:00", 2, "What if the colonists decide to fight against these taxes and demand independence?"},
    {"10/01/1789 - 10:15", 0, "Then they shall face the consequences of challenging Portuguese authority!"},
    {"10/01/1789 - 10:30", 1, "Let this decision be recorded. The collection of one hundred arrobas shall continue."},
    {"10/01/1789 - 10:45", 0, "This meeting is adjourned. The Crown will not surrender its rights over the wealth of Minas Gerais."}
};

static void xor_cipher(
    unsigned char *data,
    size_t data_len,
    const unsigned char *key,
    size_t key_len
) {
    if (data == NULL || key == NULL || key_len == 0)
        return;

    for (size_t i = 0; i < data_len; i++)
        data[i] ^= key[i % key_len];
}

static void tui_restore(void) {
    if (!tui_on)
        return;

    tui_on = 0;

    fputs("\033[r\033[?25h" RESET "\033[?1049l", stdout);
    fflush(stdout);
}

static void on_signal(int sig) {
    (void)sig;
    tui_restore();
    _exit(130);
}

static void get_size(void) {
    struct winsize ws;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0) {
        rows = ws.ws_row;
        cols = ws.ws_col;
    }
}

static void put_rep(const char *text, int count) {
    for (int i = 0; i < count; i++)
        fputs(text, stdout);
}

static void tui_init(void) {
    get_size();

    if (rows < 10)
        rows = 10;

    if (cols < 40)
        cols = 40;

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    atexit(tui_restore);

    tui_on = 1;

    fputs("\033[?1049h\033[2J\033[?25l", stdout);

    const char *title = " ROYAL COUNCIL - Lisbon, 10/01/1789 ";
    int title_len = (int)strlen(title);

    printf(
        "\033[1;1H" REV BOLD "%*s%s%*s" RESET,
        (cols - title_len) / 2,
        "",
        title,
        cols - title_len - (cols - title_len) / 2,
        ""
    );

    printf("\033[2;1H" DIM);
    put_rep("\xe2\x94\x80", cols);
    fputs(RESET, stdout);

    printf("\033[%d;1H" DIM, rows - 1);
    put_rep("\xe2\x94\x80", cols);

    printf(
        RESET "\033[%d;1H" REV " [ctrl-c] exit | intercepted transmission %*s" RESET,
        rows,
        cols - 44 > 0 ? cols - 44 : 0,
        ""
    );

    printf("\033[3;%dr", rows - 2);
    printf("\033[%d;1H", rows - 2);

    fflush(stdout);
}

static int utf8_width(const char *text, size_t len) {
    int width = 0;

    for (size_t i = 0; i < len; i++) {
        if (((unsigned char)text[i] & 0xC0) != 0x80)
            width++;
    }

    return width;
}

static void new_line(void) {
    fputs("\n  ", stdout);
}

static void chat_msg(
    const char *stamp,
    const char *who,
    const char *color,
    const char *text
) {
    int width = cols - 4;
    int col;

    new_line();

    printf(DIM "[%s]" RESET " %s%s" RESET ": ", stamp, color, who);

    col = (int)strlen(stamp) + 2 + 1 + utf8_width(who, strlen(who)) + 2;

    const char *p = text;

    while (*p) {
        const char *end = p;

        while (*end && *end != ' ')
            end++;

        int word_width = utf8_width(p, (size_t)(end - p));

        if (col + word_width > width) {
            new_line();
            fputs("    ", stdout);
            col = 4;
        }

        while (p < end) {
            fputc(*p, stdout);
            p++;
        }

        col += word_width;

        if (*end == ' ') {
            fputc(' ', stdout);
            col++;
            end++;
        }

        p = end;
    }

    fflush(stdout);
    usleep(1100000);
}

static void login(void) {
    char password[sizeof(PASS_ENC) + 1];

    for (size_t i = 0; i < sizeof(PASS_ENC); i++)
        password[i] = (char)(PASS_ENC[i] ^ 0x2a);

    password[sizeof(PASS_ENC)] = '\0';

    FILE *file = fopen("ascii.txt", "r");

    if (file == NULL) {
        perror("error opening ascii banner");
        exit(1);
    }

    int c;

    while ((c = fgetc(file)) != EOF)
        putchar(c);

    fclose(file);

    printf("passkey: ");
    fflush(stdout);

    char masterkey[256];

    if (fgets(masterkey, sizeof(masterkey), stdin) == NULL)
        exit(1);

    masterkey[strcspn(masterkey, "\n")] = '\0';

    if (strcmp(masterkey, password) != 0) {
        printf(C_RED "Access denied.\n" RESET);
        exit(1);
    }
}

static void generate_chat_key(unsigned char *key, size_t len) {
    FILE *file = fopen("/dev/urandom", "rb");

    if (file == NULL) {
        perror("random key");
        exit(1);
    }

    if (fread(key, 1, len, file) != len) {
        fclose(file);
        perror("random key");
        exit(1);
    }

    fclose(file);
}

static int hex_to_bytes(
    const char *hex,
    unsigned char *output,
    size_t output_len
) {
    if (strlen(hex) != output_len * 2)
        return 0;

    for (size_t i = 0; i < output_len; i++) {
        unsigned int value;

        if (!isxdigit((unsigned char)hex[i * 2]) ||
            !isxdigit((unsigned char)hex[i * 2 + 1]))
            return 0;

        if (sscanf(hex + i * 2, "%2x", &value) != 1)
            return 0;

        output[i] = (unsigned char)value;
    }

    return 1;
}

static void print_hex(const unsigned char *data, size_t len) {
    for (size_t i = 0; i < len; i++)
        printf("%02X", data[i]);
}

static void encrypt_messages(
    unsigned char encrypted[MAX_MESSAGES][MAX_MESSAGE_SIZE],
    size_t lengths[MAX_MESSAGES],
    const unsigned char *key
) {
    for (size_t i = 0; i < MAX_MESSAGES; i++) {
        lengths[i] = strlen(CHAT[i].text);

        memcpy(encrypted[i], CHAT[i].text, lengths[i]);

        xor_cipher(encrypted[i], lengths[i], key, KEY_SIZE);
    }
}

static void display_encrypted_messages(
    unsigned char encrypted[MAX_MESSAGES][MAX_MESSAGE_SIZE],
    const size_t lengths[MAX_MESSAGES]
) {
    printf("\n");
    printf(C_YEL BOLD "INTERCEPTED TRANSMISSION\n" RESET);
    printf(DIM "Encrypted messages detected.\n\n" RESET);

    for (size_t i = 0; i < MAX_MESSAGES; i++) {
        printf(
            DIM "[%s]" RESET " [%s]: ",
            CHAT[i].stamp,
            NAMES[CHAT[i].who]
        );

        print_hex(encrypted[i], lengths[i]);
        printf("\n");
    }
}

static void display_decrypted_messages(
    const unsigned char encrypted[MAX_MESSAGES][MAX_MESSAGE_SIZE],
    const size_t lengths[MAX_MESSAGES],
    const unsigned char *key
) {
    printf("\n");
    printf(C_GRN BOLD "KEY ACCEPTED\n" RESET);
    printf(C_GRN "DECRYPTING TRANSMISSION...\n\n" RESET);

    for (size_t i = 0; i < MAX_MESSAGES; i++) {
        unsigned char decrypted[MAX_MESSAGE_SIZE + 1];

        memcpy(decrypted, encrypted[i], lengths[i]);

        xor_cipher(decrypted, lengths[i], key, KEY_SIZE);

        decrypted[lengths[i]] = '\0';

        chat_msg(
            CHAT[i].stamp,
            NAMES[CHAT[i].who],
            COLORS[CHAT[i].who],
            (const char *)decrypted
        );
    }

    printf("\n");
    printf(C_MAG "-- MEETING ENDED --\n" RESET);
}

static void run_chat(void) {
    unsigned char key[KEY_SIZE];

    unsigned char encrypted[MAX_MESSAGES][MAX_MESSAGE_SIZE] = {{0}};
    size_t lengths[MAX_MESSAGES] = {0};

    char input[256];

    generate_chat_key(key, sizeof(key));

    encrypt_messages(encrypted, lengths, key);

    if (isatty(STDOUT_FILENO))
        tui_init();

    display_encrypted_messages(encrypted, lengths);

    if (tui_on)
        tui_restore();

    printf("\n");
    printf(C_CYN "Decryption key (HEX): " RESET);
    fflush(stdout);

    if (fgets(input, sizeof(input), stdin) == NULL) {
        memset(key, 0, sizeof(key));
        exit(1);
    }

    input[strcspn(input, "\r\n")] = '\0';

    unsigned char supplied_key[KEY_SIZE];

    if (!hex_to_bytes(input, supplied_key, KEY_SIZE)) {
        printf(C_RED "Invalid key format.\n" RESET);
        memset(key, 0, sizeof(key));
        exit(1);
    }

    if (memcmp(supplied_key, key, KEY_SIZE) != 0) {
        printf(C_RED "Decryption failed. Incorrect key.\n" RESET);
        memset(key, 0, sizeof(key));
        memset(supplied_key, 0, sizeof(supplied_key));
        exit(1);
    }

    display_decrypted_messages(encrypted, lengths, supplied_key);

    memset(key, 0, sizeof(key));
    memset(supplied_key, 0, sizeof(supplied_key));
}

static void save_state(const unsigned char *encrypted, size_t len) {
    FILE *file = fopen(STATE_FILE, "w");

    if (file == NULL) {
        perror("state");
        exit(1);
    }

    for (size_t i = 0; i < len; i++)
        fprintf(file, "%02X", encrypted[i]);

    fputc('\n', file);
    fclose(file);
}

static size_t load_state(unsigned char *encrypted, size_t capacity) {
    char buffer[256];

    FILE *file = fopen(STATE_FILE, "r");

    if (file == NULL)
        return 0;

    if (fgets(buffer, sizeof(buffer), file) == NULL) {
        fclose(file);
        return 0;
    }

    fclose(file);

    buffer[strcspn(buffer, "\r\n")] = '\0';

    size_t hex_len = strlen(buffer);

    if (hex_len == 0 || hex_len % 2 != 0 || hex_len / 2 > capacity)
        return 0;

    for (size_t i = 0; i < hex_len / 2; i++) {
        unsigned int value;

        if (!isxdigit((unsigned char)buffer[i * 2]) ||
            !isxdigit((unsigned char)buffer[i * 2 + 1]))
            return 0;

        if (sscanf(buffer + i * 2, "%2x", &value) != 1)
            return 0;

        encrypted[i] = (unsigned char)value;
    }

    return hex_len / 2;
}

static size_t random_flag(unsigned char *output, size_t capacity) {
    unsigned char random_bytes[16];

    FILE *file = fopen("/dev/urandom", "rb");

    if (file == NULL || fread(random_bytes, 1, sizeof(random_bytes), file) != sizeof(random_bytes)) {
        if (file != NULL)
            fclose(file);

        perror("urandom");
        exit(1);
    }

    fclose(file);

    char hex[33];

    for (int i = 0; i < 16; i++)
        sprintf(hex + i * 2, "%02x", random_bytes[i]);

    snprintf((char *)output, capacity, "flag{%s}", hex);

    return strlen((char *)output);
}

static int verify(const char *attempt) {
    unsigned char encrypted[64];
    unsigned char candidate[64];

    size_t len = load_state(encrypted, sizeof(encrypted));
    size_t key_len = sizeof(FLAG_KEY) - 1;
    size_t attempt_len = strlen(attempt);

    if (len == 0) {
        printf(C_YEL "\nNo meeting recorded. Run ./ctf first.\n\n" RESET);
        return 1;
    }

    if (attempt_len != len) {
        printf(C_RED "\nDerrama! The gold does not match.\n\n" RESET);
        return 1;
    }

    memcpy(candidate, attempt, attempt_len);

    xor_cipher(candidate, attempt_len, FLAG_KEY, key_len);

    if (memcmp(candidate, encrypted, len) != 0) {
        printf(C_RED "\nDerrama! The gold does not match.\n\n" RESET);
        return 1;
    }

    printf("\n");
    printf(C_GRN "+--------------------------------------------------+\n");
    printf("|                                                  |\n");
    printf("|   FREEDOM, EVEN IF LATE!                         |\n");
    printf("|                                                  |\n");
    printf("|   You decrypted the Royal Council conversation. |\n");
    printf("|   The Minas Conspiracy is avenged.               |\n");
    printf("|                                                  |\n");
    printf("+--------------------------------------------------+\n" RESET);

    printf(DIM "\nAccepted flag: %s\n\n" RESET, attempt);

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc >= 2)
        return verify(argv[1]);

    login();

    run_chat();

    unsigned char flag[64];

    size_t len = random_flag(flag, sizeof(flag));

    xor_cipher(flag, len, FLAG_KEY, sizeof(FLAG_KEY) - 1);

    save_state(flag, len);

    printf("\n");
    printf(C_GRN "Meeting recorded successfully.\n" RESET);

    return 0;
}

