// Console input and output.
// Input is from the keyboard or serial port.
// Output is written to the screen and serial port.

#include "types.h"
#include "defs.h"
#include "param.h"
#include "traps.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "x86.h"

static void consputc(int);

static int panicked = 0;

static struct {
  struct spinlock lock;
  int locking;
} cons;

static void
printint(int xx, int base, int sign)
{
  static char digits[] = "0123456789abcdef";
  char buf[16];
  int i;
  uint x;

  if(sign && (sign = xx < 0))
    x = -xx;
  else
    x = xx;

  i = 0;
  do{
    buf[i++] = digits[x % base];
  }while((x /= base) != 0);

  if(sign)
    buf[i++] = '-';

  while(--i >= 0)
    consputc(buf[i]);
}
//PAGEBREAK: 50

// Print to the console. only understands %d, %x, %p, %s.
void
cprintf(char *fmt, ...)
{
  int i, c, locking;
  uint *argp;
  char *s;

  locking = cons.locking;
  if(locking)
    acquire(&cons.lock);

  if (fmt == 0)
    panic("null fmt");

  argp = (uint*)(void*)(&fmt + 1);
  for(i = 0; (c = fmt[i] & 0xff) != 0; i++){
    if(c != '%'){
      consputc(c);
      continue;
    }
    c = fmt[++i] & 0xff;
    if(c == 0)
      break;
    switch(c){
    case 'd':
      printint(*argp++, 10, 1);
      break;
    case 'x':
    case 'p':
      printint(*argp++, 16, 0);
      break;
    case 's':
      if((s = (char*)*argp++) == 0)
        s = "(null)";
      for(; *s; s++)
        consputc(*s);
      break;
    case '%':
      consputc('%');
      break;
    default:
      // Print unknown % sequence to draw attention.
      consputc('%');
      consputc(c);
      break;
    }
  }

  if(locking)
    release(&cons.lock);
}

void
panic(char *s)
{
  int i;
  uint pcs[10];

  cli();
  cons.locking = 0;
  // use lapiccpunum so that we can call panic from mycpu()
  cprintf("lapicid %d: panic: ", lapicid());
  cprintf(s);
  cprintf("\n");
  getcallerpcs(&s, pcs);
  for(i=0; i<10; i++)
    cprintf(" %p", pcs[i]);
  panicked = 1; // freeze other CPU
  for(;;)
    ;
}

//PAGEBREAK: 50
#define BACKSPACE 0x100
#define CRTPORT 0x3d4

static int
cgagetpos(void)
{
  int pos;

  outb(CRTPORT, 14);
  pos = inb(CRTPORT+1) << 8;
  outb(CRTPORT, 15);
  pos |= inb(CRTPORT+1);

  return pos;
}

static void
cgasetpos(int pos)
{
  outb(CRTPORT, 14);
  outb(CRTPORT+1, pos >> 8);
  outb(CRTPORT, 15);
  outb(CRTPORT+1, pos);
}
static ushort *crt = (ushort*)P2V(0xb8000);  // CGA memory

static void
cgaputc(int c)
{
  int pos;

  // Cursor position: col + 80*row.
  pos = cgagetpos();

  if(c == '\n')
    pos += 80 - pos%80;
  else if(c == BACKSPACE){
    if(pos > 0) --pos;
  } else
    crt[pos++] = (c&0xff) | 0x0700;  // black on white

  if(pos < 0 || pos > 25*80)
    panic("pos under/overflow");

  if((pos/80) >= 24){  // Scroll up.
    memmove(crt, crt+80, sizeof(crt[0])*23*80);
    pos -= 80;
    memset(crt+pos, 0, sizeof(crt[0])*(24*80 - pos));
  }

  cgasetpos(pos);
  crt[pos] = ' ' | 0x0700;
}

void
consputc(int c)
{
  if(panicked){
    cli();
    for(;;)
      ;
  }

  if(c == BACKSPACE){
    uartputc('\b'); uartputc(' '); uartputc('\b');
  } else
    uartputc(c);
  cgaputc(c);
}

#define INPUT_BUF 128
struct {
  char buf[INPUT_BUF];
  uint r;  // Read index
  uint w;  // Write index
  uint e;  // Edit index
  uint pos;  // Cursor index
  uint anchor;
  uint selstart;
  uint selend;
  int selecting;
  int selected;
  char copy[INPUT_BUF];
  uint copylen;
} input;

#define C(x)  ((x)-'@')  // Control-x

static void
inputmoveto(uint pos)
{
  int delta;

  delta = (int)(pos - input.w) - (int)(input.pos - input.w);
  cgasetpos(cgagetpos() + delta);
  input.pos = pos;
}

static void
inputredraw(void)
{
  while(input.pos != input.e){
    consputc(input.buf[input.pos % INPUT_BUF]);
    input.pos++;
  }
}

static void
inputhighlight(void)
{
  uint i, start, end;
  int origin;

  origin = cgagetpos() - (int)(input.pos - input.w);
  if(origin < 0 || origin + (int)(input.e-input.w) > 24*80)
    return;
  start = input.selstart - input.w;
  end = input.selend - input.w;
  for(i = 0; i < input.e-input.w; i++)
    crt[origin+i] = (crt[origin+i] & 0xff) |
      ((input.selected && i >= start && i < end) ? 0x1f00 : 0x0700);
}

static int
inputreplace(char *text, uint n)
{
  uint start, end, removed, suffix, i, oldend;

  start = input.selected ? input.selstart : input.pos;
  end = input.selected ? input.selend : input.pos;
  removed = end - start;
  if(n > INPUT_BUF - (input.e-input.r-removed))
    return 0;
  suffix = input.e - end;
  oldend = input.e;
  inputmoveto(start);
  if(n > removed){
    for(i = suffix; i != 0; i--)
      input.buf[(start+n+i-1) % INPUT_BUF] =
        input.buf[(end+i-1) % INPUT_BUF];
  } else {
    for(i = 0; i < suffix; i++)
      input.buf[(start+n+i) % INPUT_BUF] =
        input.buf[(end+i) % INPUT_BUF];
  }
  for(i = 0; i < n; i++)
    input.buf[(start+i) % INPUT_BUF] = text[i];
  input.e = oldend - removed + n;
  input.selecting = input.selected = 0;
  inputredraw();
  if(removed > n){
    for(i = 0; i < removed-n; i++){
      consputc(' ');
      input.pos++;
    }
  }
  inputmoveto(start+n);
  inputhighlight();
  return 1;
}


void
consoleintr(int (*getc)(void))
{
  int c, doprocdump = 0;
  uint i;
  char ch;

  acquire(&cons.lock);
  while((c = getc()) >= 0){
    if(c == 0)
      continue;
    if(c == C('I')){
      if(!input.selecting){
        input.selected = 0;
        input.anchor = input.pos;
        input.selecting = 1;
      } else {
        if(input.anchor-input.w < input.pos-input.w){
          input.selstart = input.anchor;
          input.selend = input.pos;
        } else {
          input.selstart = input.pos;
          input.selend = input.anchor;
        }
        input.selecting = 0;
        input.selected = input.selstart != input.selend;
      }
      inputhighlight();
      continue;
    }
    if(input.selecting && c != 0xE4 && c != 0xE5 &&
       c != C('Q') && c != C('E'))
      continue;
    if(input.selected && (c == 0xE4 || c == 0xE5 ||
       c == C('Q') || c == C('E'))){
      input.selected = 0;
      inputhighlight();
    }
    switch(c){
    case 0xE4:  // Left arrow
      if(input.pos != input.w)
        inputmoveto(input.pos - 1);
      continue;

    case 0xE5:  // Right arrow
      if(input.pos != input.e)
        inputmoveto(input.pos + 1);
      continue;

    case C('Q'):  // Start of input
      inputmoveto(input.w);
      continue;

    case C('E'):  // End of input
      inputmoveto(input.e);
      continue;
    }

    c = (c == '\r') ? '\n' : c;
    switch(c){
    case C('P'):  // Process listing.
      // procdump() locks cons.lock indirectly; invoke later
      doprocdump = 1;
      break;
    case C('U'):  // Kill line.
      input.selected = 0;
      inputhighlight();
      inputmoveto(input.e);
      while(input.e != input.w &&
            input.buf[(input.e-1) % INPUT_BUF] != '\n'){
        input.e--;
        input.pos--;
        consputc(BACKSPACE);
      }
      break;
    case C('H'): case '\x7f':  // Backspace
      if(input.selected)
        inputreplace(0, 0);
      else if(input.pos != input.w){
        input.selstart = input.pos - 1;
        input.selend = input.pos;
        input.selected = 1;
        inputreplace(0, 0);
      }
      break;
    case C('C'):
      if(input.selected){
        input.copylen = input.selend - input.selstart;
        for(i = 0; i < input.copylen; i++)
          input.copy[i] = input.buf[(input.selstart+i) % INPUT_BUF];
      }
      break;
    case C('V'):
      if(input.copylen != 0)
        inputreplace(input.copy, input.copylen);
      break;
    default:
      if(c == '\n' || c == C('D')){
        if(input.e-input.r < INPUT_BUF){
          input.selected = 0;
          inputhighlight();
          inputmoveto(input.e);
          input.buf[input.e++ % INPUT_BUF] = c;
          consputc(c);
          input.pos = input.e;
          input.w = input.e;
          wakeup(&input.r);
        }
      } else {
        ch = c;
        inputreplace(&ch, 1);
      }
      break;
    }
    if(input.e-input.r == INPUT_BUF && input.w != input.e){
      input.selected = 0;
      inputhighlight();
      inputmoveto(input.e);
      input.w = input.e;
      wakeup(&input.r);
    }
  }
  release(&cons.lock);
  if(doprocdump) {
    procdump();  // now call procdump() wo. cons.lock held
  }
}

int
consoleread(struct inode *ip, char *dst, int n)
{
  uint target;
  int c;

  iunlock(ip);
  target = n;
  acquire(&cons.lock);
  while(n > 0){
    while(input.r == input.w){
      if(myproc()->killed){
        release(&cons.lock);
        ilock(ip);
        return -1;
      }
      sleep(&input.r, &cons.lock);
    }
    c = input.buf[input.r++ % INPUT_BUF];
    if(c == C('D')){  // EOF
      if(n < target){
        // Save ^D for next time, to make sure
        // caller gets a 0-byte result.
        input.r--;
      }
      break;
    }
    *dst++ = c;
    --n;
    if(c == '\n')
      break;
  }
  release(&cons.lock);
  ilock(ip);

  return target - n;
}

int
consolewrite(struct inode *ip, char *buf, int n)
{
  int i;

  iunlock(ip);
  acquire(&cons.lock);
  for(i = 0; i < n; i++)
    consputc(buf[i] & 0xff);
  release(&cons.lock);
  ilock(ip);

  return n;
}

void
consoleinit(void)
{
  initlock(&cons.lock, "console");

  devsw[CONSOLE].write = consolewrite;
  devsw[CONSOLE].read = consoleread;
  cons.locking = 1;

  ioapicenable(IRQ_KBD, 0);
}

