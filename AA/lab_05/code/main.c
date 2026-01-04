#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include <stdint.h>

#define MIN_BIT_LEN 107
#define MAX_BIT_LEN 160
#define GENERATORS_COUNT 3

#define COMPLETE_BYTES(x) ((x) / 8)
#define COVERED_BYTES(x) ((((x) - 1) / 8) + 1)
#define REMAINING_BITS(x) ((x) % 8)

#define FILENAME "random_bits.bin"

volatile sig_atomic_t keep_running = 1;

void signal_handler(int sig) {
    keep_running = 0;
}

struct __sequence_t {
    uint8_t bytes[COVERED_BYTES(MAX_BIT_LEN)];
    size_t bit_length;
};
typedef struct __sequence_t sequence_t;

void print_seq(uint8_t *bytes, size_t bit_length,  FILE* f)
{
    size_t completed_bytes_count = COMPLETE_BYTES(bit_length);
    size_t remaining_bits_count = REMAINING_BITS(bit_length);
    for (int i = 0; i < completed_bytes_count; i++)
    {
        for (int j = 7; j >= 0; j--) {
            fprintf(f, "%u", (bytes[i] >> j) & 1);
        }
        //fprintf(f, "\n");
    }
    for (int j = 7; j >= 8 - remaining_bits_count; j--) {
        fprintf(f, "%u", (bytes[completed_bytes_count] >> j) & 1);
    }
    // if (remaining_bits_count) {
         fprintf(f, "\n");
    // }
}

void generator(int pipefd[2]) {
    close(pipefd[0]);
    printf("Генератор %d начал работу. Для остановки - Ctrl+C.\n", getpid());

    char fn[32];
    sprintf(fn, "gen_%d.txt", getpid()); 
    FILE* fl = fopen(fn, "w");
    if (fl == NULL) {
        perror("open");
        exit(EXIT_FAILURE);
    }
    sequence_t seq;
    size_t l;
    while (keep_running) {
        l = MIN_BIT_LEN + (random() % (MAX_BIT_LEN - MIN_BIT_LEN + 1));
        seq.bit_length = l;

        for (int i = 0; i < COVERED_BYTES(l); i++) {
            seq.bytes[i] = random();
        }

        int written = write(pipefd[1], &seq, sizeof(sequence_t));
        if (written != sizeof(sequence_t)) {
            if (keep_running) {
                perror("write");
            }
            break;
        }

        // логирование
        //fprintf(fl, "Сгенерировано битов: %ld\n", l);
        print_seq(seq.bytes, seq.bit_length, fl);
        fprintf(fl, "\n");

        sleep(1); // демонстрационное
    }
    close(pipefd[1]);
    fclose(fl);
    printf("Генератор %d остановлен.\n", getpid());
    exit(EXIT_SUCCESS);
}

void writer(int pipefd[2]) {
    close(pipefd[1]);

    FILE *file = fopen(FILENAME, "w+b");
    if (file == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    FILE* fl = fopen("wrt.txt", "w");
    if (fl == NULL) {
        perror("open");
        exit(EXIT_FAILURE);
    }

    size_t total_bits_written = 0;
    uint8_t last_byte = 0, combined_byte;
    sequence_t seq;
    size_t offset_from_prev, offset_to_next;

    printf("Записывающий поток %d начал работу.\n", getpid());

    while (keep_running) {
        int bytes_read = read(pipefd[0], &seq, sizeof(sequence_t));
        if (bytes_read == 0) {
            break;
        }
        else if (bytes_read < 0) {
            if (errno != EINTR) {
                perror("read");
            }
        }

        offset_from_prev = REMAINING_BITS(total_bits_written);
        offset_to_next = 8 - offset_from_prev;

        if (offset_from_prev) {
            fseek(file, -1, SEEK_END);
            fread(&last_byte, 1, 1, file);
            fseek(file, -1, SEEK_END);
        } else {
            fseek(file, 0, SEEK_END);
        }

        last_byte &= (~0u << offset_to_next);

        for (int i = 0; i < COVERED_BYTES(seq.bit_length); i++) {
            combined_byte = ((seq.bytes[i] >> offset_from_prev) | last_byte);
            last_byte = seq.bytes[i] << offset_to_next;
            fwrite(&combined_byte, 1, 1, file); fflush(file);
        }
        if (REMAINING_BITS(seq.bit_length - 1) + offset_from_prev > 7) {
            fwrite(&last_byte, 1, 1, file); fflush(file);
        }
        total_bits_written += seq.bit_length;

        { // логирование
            // fprintf(fl, "В файл записано %ld байт; файл содержит %ld байт.\n", seq.bit_length, total_bits_written); fflush(stdout);
            // fprintf(fl, "Cодержимое:\n");
            uint8_t buff[1024];
            fseek(file,0,SEEK_END);
            size_t size = ftell(file);
            rewind(file);
            fread(buff, 1, size, file);
            print_seq(buff, total_bits_written, fl);
            fprintf(fl, "\n");
        }
    }

    fclose(file);
    close(pipefd[0]);
    fclose(fl);
    printf("Записывающий поток %d завершен.\n", getpid());
    exit(EXIT_SUCCESS);
}

int main() {
    int pipefd[2];
    pid_t pid;

    signal(SIGINT, signal_handler);

    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < GENERATORS_COUNT + 1; i++) {
        pid = fork();
        if (pid == -1) {
            perror("fork");
            exit(EXIT_FAILURE);
        }
        if (pid == 0) {
            srandom(time(NULL) ^ getpid());
            if (i == 0) {
                writer(pipefd);
            }
            else {
                generator(pipefd);
            }
        }
    }
    close(pipefd[0]);
    close(pipefd[1]);

    for (int i = 0; i < GENERATORS_COUNT + 1; i++) {
        wait(NULL);
    }
    exit(EXIT_SUCCESS);
}
