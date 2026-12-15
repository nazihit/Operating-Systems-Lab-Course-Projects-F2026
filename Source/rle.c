#include "types.h"
#include "user.h"
#include "fcntl.h"

#define BUFSIZE 512
#define MAX_COUNT 2147483647

/* Write all bytes, accounting for a possible short write. */
static int
write_all(int fd, const char *data, int length)
{
  int done = 0;
  while(done < length){
    int n = write(fd, data + done, length - done);
    if(n <= 0)
      return -1;
    done += n;
  }
  return 0;
}

/* Write one run in the required format: character,count; */
static int
write_run(int fd, char ch, int count)
{
  char digits[16];
  int n = 0;
  char comma = ',';
  char semicolon = ';';

  if(write_all(fd, &ch, 1) < 0)
    return -1;
  if(write_all(fd, &comma, 1) < 0)
    return -1;

  do {
    digits[n++] = (char)('0' + (count % 10));
    count /= 10;
  } while(count > 0);

  while(n > 0){
    n--;
    if(write_all(fd, &digits[n], 1) < 0)
      return -1;
  }

  return write_all(fd, &semicolon, 1);
}

static int
encode_file(int in_fd, int out_fd)
{
  char buf[BUFSIZE];
  int nread;
  int i;
  int have_char = 0;
  char previous = 0;
  int count = 0;

  while((nread = read(in_fd, buf, sizeof(buf))) > 0){
    for(i = 0; i < nread; i++){
      if(!have_char){
        previous = buf[i];
        count = 1;
        have_char = 1;
      } else if(buf[i] == previous){
        if(count == MAX_COUNT)
          return -1;
        count++;
      } else {
        if(write_run(out_fd, previous, count) < 0)
          return -1;
        previous = buf[i];
        count = 1;
      }
    }
  }

  if(nread < 0)
    return -1;

  if(have_char && write_run(out_fd, previous, count) < 0)
    return -1;

  return 0;
}

static int
write_repeated(int fd, char ch, int count)
{
  char outbuf[128];
  int i;

  while(count > 0){
    int chunk = count < (int)sizeof(outbuf) ? count : (int)sizeof(outbuf);
    for(i = 0; i < chunk; i++)
      outbuf[i] = ch;
    if(write_all(fd, outbuf, chunk) < 0)
      return -1;
    count -= chunk;
  }

  return 0;
}

/*
 * Parse records of the form: character,decimal-count;
 * The final semicolon is accepted, as in the assignment's example.
 * A missing final semicolon is also accepted.
 */
static int
decode_file(int in_fd, int out_fd)
{
  char buf[BUFSIZE];
  int nread;
  int i;
  int state = 0;       /* 0: character, 1: comma, 2: decimal count */
  int saw_input = 0;
  int ended_after_record = 0;
  int saw_digit = 0;
  char value = 0;
  int count = 0;

  while((nread = read(in_fd, buf, sizeof(buf))) > 0){
    for(i = 0; i < nread; i++){
      char c = buf[i];
      saw_input = 1;

      if(state == 0){
        value = c;
        state = 1;
        ended_after_record = 0;
      } else if(state == 1){
        if(c != ',')
          return -1;
        count = 0;
        saw_digit = 0;
        state = 2;
      } else {
        if(c >= '0' && c <= '9'){
          int digit = c - '0';
          if(count > (MAX_COUNT - digit) / 10)
            return -1;
          count = count * 10 + digit;
          saw_digit = 1;
        } else if(c == ';'){
          if(!saw_digit || count <= 0)
            return -1;
          if(write_repeated(out_fd, value, count) < 0)
            return -1;
          state = 0;
          ended_after_record = 1;
        } else {
          return -1;
        }
      }
    }
  }

  if(nread < 0)
    return -1;

  /* Accept a final record without a semicolon. */
  if(state == 2 && saw_digit && count > 0)
    return write_repeated(out_fd, value, count);

  /* An empty input or a final semicolon is valid. */
  if(state == 0 && (!saw_input || ended_after_record))
    return 0;

  return -1;
}

int
main(int argc, char *argv[])
{
  int in_fd;
  int out_fd;
  int status;
  const char *outname;

  if(argc != 3){
    printf(2, "Usage: rle encode|decode input-file\n");
    exit();
  }

  if(strcmp(argv[1], "encode") == 0){
    outname = "encoded.txt";
  } else if(strcmp(argv[1], "decode") == 0){
    outname = "decoded.txt";
  } else {
    printf(2, "rle: invalid mode (use encode or decode)\n");
    exit();
  }

  in_fd = open(argv[2], O_RDONLY);
  if(in_fd < 0){
    printf(2, "rle: cannot open input file: %s\n", argv[2]);
    exit();
  }

  /*
   * xv6-public's open flags do not include O_TRUNC. Removing the old output
   * file first avoids stale trailing bytes. The input is already open, so
   * even if input and output names are the same, the open descriptor still
   * refers to the original inode while a new output file is created.
   */
  unlink(outname);
  out_fd = open(outname, O_CREATE | O_WRONLY);
  if(out_fd < 0){
    printf(2, "rle: cannot create output file: %s\n", outname);
    close(in_fd);
    exit();
  }

  if(strcmp(argv[1], "encode") == 0)
    status = encode_file(in_fd, out_fd);
  else
    status = decode_file(in_fd, out_fd);

  if(close(in_fd) < 0)
    status = -1;
  if(close(out_fd) < 0)
    status = -1;

  if(status < 0){
    if(strcmp(argv[1], "encode") == 0)
      printf(2, "rle: encoding failed (I/O error or run-length overflow)\n");
    else
      printf(2, "rle: decoding failed (I/O error or invalid encoded format)\n");
  }

  exit();
}
