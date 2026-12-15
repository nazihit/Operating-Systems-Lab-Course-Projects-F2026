// Shell.

#include "types.h"
#include "user.h"
#include "fcntl.h"

// Parsed command representation
#define EXEC  1
#define REDIR 2
#define PIPE  3
#define LIST  4
#define BACK  5

#define MAXARGS 10

#define MAXALIASES 10
#define ALIASBUFSIZE 100

static struct {
  char name[ALIASBUFSIZE];
  char value[ALIASBUFSIZE];
} aliases[MAXALIASES];
static int aliascount;

#define MAXHISTORY 10

static struct {
  char text[ALIASBUFSIZE];
  uint number;
} history[MAXHISTORY];
static int historycount;
static int historystart;
static uint historynext = 1;

static int
aliasspace(int c)
{
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v';
}

static int
historyblank(char *buf)
{
  while(aliasspace(*buf))
    buf++;
  return *buf == 0;
}

static void
historyadd(char *buf)
{
  int slot, n, i;

  n = strlen(buf);
  while(n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r'))
    n--;
  if(n == 0 || n >= ALIASBUFSIZE)
    return;
  if(historycount < MAXHISTORY){
    slot = (historystart+historycount) % MAXHISTORY;
    historycount++;
  } else {
    slot = historystart;
    historystart = (historystart+1) % MAXHISTORY;
  }
  for(i = 0; i < n; i++)
    history[slot].text[i] = buf[i];
  history[slot].text[n] = 0;
  history[slot].number = historynext++;
}

static int
historyexpand(char *buf, int nbuf)
{
  char expanded[ALIASBUFSIZE];
  char *start, *end;
  int n, i, j, slot, found, digits, prefix, value, suffix;
  uint number, digit;

  start = buf;
  while(aliasspace(*start))
    start++;
  if(*start != '!')
    return 0;
  end = start + 1;
  while(*end && !strchr(" \t\r\n\v<|>&;()", *end))
    end++;
  n = end - start;
  found = -1;
  if(n == 2 && start[1] == '!'){
    if(historycount > 0)
      found = (historystart+historycount-1) % MAXHISTORY;
  } else if(n > 1){
    digits = 1;
    for(i = 1; i < n; i++)
      if(start[i] < '0' || start[i] > '9')
        digits = 0;
    if(digits){
      number = 0;
      for(i = 1; i < n; i++){
        digit = start[i] - '0';
        if(number > (0xffffffffU-digit)/10){
          printf(2, "history: invalid number\n");
          return -1;
        }
        number = number*10 + digit;
      }
      for(i = 0; i < historycount; i++){
        slot = (historystart+i) % MAXHISTORY;
        if(history[slot].number == number){
          found = slot;
          break;
        }
      }
    } else {
      for(i = historycount-1; i >= 0; i--){
        slot = (historystart+i) % MAXHISTORY;
        for(j = 0; j < n-1 && history[slot].text[j] &&
            history[slot].text[j] == start[j+1]; j++)
          ;
        if(j == n-1){
          found = slot;
          break;
        }
      }
    }
  }
  if(found < 0){
    printf(2, "history: event not found\n");
    return -1;
  }
  prefix = start - buf;
  value = strlen(history[found].text);
  suffix = strlen(end);
  n = prefix + value + suffix;
  if(n >= nbuf || n >= ALIASBUFSIZE){
    printf(2, "history: expanded command too long\n");
    return -1;
  }
  for(i = 0; i < prefix; i++)
    expanded[i] = buf[i];
  for(i = 0; i < value; i++)
    expanded[prefix+i] = history[found].text[i];
  for(i = 0; i <= suffix; i++)
    expanded[prefix+value+i] = end[i];
  for(i = 0; i <= n; i++)
    buf[i] = expanded[i];
  return 1;
}

static int
historyshow(char *buf)
{
  char *p;
  int i, slot;

  p = buf;
  while(aliasspace(*p))
    p++;
  for(i = 0; i < 7 && p[i] == "history"[i]; i++)
    ;
  if(i != 7 || (p[7] != 0 && !aliasspace(p[7])))
    return 0;
  p += 7;
  while(aliasspace(*p))
    p++;
  if(*p != 0){
    printf(2, "history: no arguments expected\n");
    return 1;
  }
  for(i = 0; i < historycount; i++){
    slot = (historystart+i) % MAXHISTORY;
    printf(1, "%d %s\n", history[slot].number, history[slot].text);
  }
  return 1;
}

static int
aliaslookup(char *name, int n)
{
  int i, j;

  for(i = 0; i < aliascount; i++){
    if((int)strlen(aliases[i].name) != n)
      continue;
    for(j = 0; j < n && aliases[i].name[j] == name[j]; j++)
      ;
    if(j == n)
      return i;
  }
  return -1;
}

static int
aliasdefine(char *buf)
{
  char *p, *name, *value, *q;
  int i, slot, nname, nvalue;

  p = buf;
  while(aliasspace(*p))
    p++;
  for(i = 0; i < 5 && p[i] == "alias"[i]; i++)
    ;
  if(i != 5 || (p[5] != 0 && !aliasspace(p[5])))
    return 0;
  p += 5;
  while(aliasspace(*p))
    p++;
  if(*p == 0){
    for(i = 0; i < aliascount; i++)
      printf(1, "alias %s=%s\n", aliases[i].name, aliases[i].value);
    return 1;
  }
  name = p;
  while(*p && *p != '=' && !aliasspace(*p)){
    if(strchr("<|>&;()", *p))
      break;
    p++;
  }
  if(p == name || *p != '='){
    printf(2, "alias: use alias name=command\n");
    return 1;
  }
  nname = p - name;
  value = p + 1;
  nvalue = strlen(value);
  while(nvalue > 0 && (value[nvalue-1] == '\n' || value[nvalue-1] == '\r'))
    nvalue--;
  q = value;
  while(q < value+nvalue && aliasspace(*q))
    q++;
  if(q == value+nvalue || nname >= ALIASBUFSIZE || nvalue >= ALIASBUFSIZE){
    printf(2, "alias: invalid name or command\n");
    return 1;
  }
  slot = aliaslookup(name, nname);
  if(slot < 0){
    if(aliascount == MAXALIASES){
      printf(2, "alias: table full (maximum 10)\n");
      return 1;
    }
    slot = aliascount++;
  }
  for(i = 0; i < nname; i++)
    aliases[slot].name[i] = name[i];
  aliases[slot].name[nname] = 0;
  for(i = 0; i < nvalue; i++)
    aliases[slot].value[i] = value[i];
  aliases[slot].value[nvalue] = 0;
  return 1;
}

static int
aliasexpand(char *buf, int nbuf)
{
  char expanded[ALIASBUFSIZE];
  char *start, *end;
  int slot, prefix, value, suffix, i, n;

  start = buf;
  while(aliasspace(*start))
    start++;
  end = start;
  while(*end && !strchr(" \t\r\n\v<|>&;()", *end))
    end++;
  slot = aliaslookup(start, end-start);
  if(slot < 0)
    return 0;
  prefix = start - buf;
  value = strlen(aliases[slot].value);
  suffix = strlen(end);
  n = prefix + value + suffix;
  if(n >= nbuf || n >= ALIASBUFSIZE){
    printf(2, "alias: expanded command too long\n");
    return -1;
  }
  for(i = 0; i < prefix; i++)
    expanded[i] = buf[i];
  for(i = 0; i < value; i++)
    expanded[prefix+i] = aliases[slot].value[i];
  for(i = 0; i <= suffix; i++)
    expanded[prefix+value+i] = end[i];
  for(i = 0; i <= n; i++)
    buf[i] = expanded[i];
  return 0;
}

struct cmd {
  int type;
};

struct execcmd {
  int type;
  char *argv[MAXARGS];
  char *eargv[MAXARGS];
};

struct redircmd {
  int type;
  struct cmd *cmd;
  char *file;
  char *efile;
  int mode;
  int fd;
};

struct pipecmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct listcmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct backcmd {
  int type;
  struct cmd *cmd;
};

int fork1(void);  // Fork but panics on failure.
void panic(char*);
struct cmd *parsecmd(char*);

// Execute cmd.  Never returns.
void
runcmd(struct cmd *cmd)
{
  int p[2];
  struct backcmd *bcmd;
  struct execcmd *ecmd;
  struct listcmd *lcmd;
  struct pipecmd *pcmd;
  struct redircmd *rcmd;

  if(cmd == 0)
    exit();

  switch(cmd->type){
  default:
    panic("runcmd");

  case EXEC:
    ecmd = (struct execcmd*)cmd;
    if(ecmd->argv[0] == 0)
      exit();
    exec(ecmd->argv[0], ecmd->argv);
    printf(2, "exec %s failed\n", ecmd->argv[0]);
    break;

  case REDIR:
    rcmd = (struct redircmd*)cmd;
    close(rcmd->fd);
    if(open(rcmd->file, rcmd->mode) < 0){
      printf(2, "open %s failed\n", rcmd->file);
      exit();
    }
    runcmd(rcmd->cmd);
    break;

  case LIST:
    lcmd = (struct listcmd*)cmd;
    if(fork1() == 0)
      runcmd(lcmd->left);
    wait();
    runcmd(lcmd->right);
    break;

  case PIPE:
    pcmd = (struct pipecmd*)cmd;
    if(pipe(p) < 0)
      panic("pipe");
    if(fork1() == 0){
      close(1);
      dup(p[1]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->left);
    }
    if(fork1() == 0){
      close(0);
      dup(p[0]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->right);
    }
    close(p[0]);
    close(p[1]);
    wait();
    wait();
    break;

  case BACK:
    bcmd = (struct backcmd*)cmd;
    if(fork1() == 0)
      runcmd(bcmd->cmd);
    break;
  }
  exit();
}

int
getcmd(char *buf, int nbuf)
{
  printf(2, "$ ");
  memset(buf, 0, nbuf);
  gets(buf, nbuf);
  if(buf[0] == 0) // EOF
    return -1;
  return 0;
}

int
main(void)
{
  static char buf[100];
  int fd, expanded;

  // Ensure that three file descriptors are open.
  while((fd = open("console", O_RDWR)) >= 0){
    if(fd >= 3){
      close(fd);
      break;
    }
  }

  // Read and run input commands.
  while(getcmd(buf, sizeof(buf)) >= 0){
    if(historyblank(buf))
      continue;
    expanded = historyexpand(buf, sizeof(buf));
    if(expanded < 0)
      continue;
    if(expanded){
      printf(1, "%s", buf);
      if(buf[strlen(buf)-1] != '\n')
        printf(1, "\n");
    }
    historyadd(buf);
    if(aliasdefine(buf))
      continue;
    if(aliasexpand(buf, sizeof(buf)) < 0)
      continue;
    if(aliasdefine(buf))
      continue;
    if(historyshow(buf))
      continue;
    if(buf[0] == 'c' && buf[1] == 'd' && buf[2] == ' '){
      // Chdir must be called by the parent, not the child.
      buf[strlen(buf)-1] = 0;  // chop \n
      if(chdir(buf+3) < 0)
        printf(2, "cannot cd %s\n", buf+3);
      continue;
    }
    if(fork1() == 0)
      runcmd(parsecmd(buf));
    wait();
  }
  exit();
}

void
panic(char *s)
{
  printf(2, "%s\n", s);
  exit();
}

int
fork1(void)
{
  int pid;

  pid = fork();
  if(pid == -1)
    panic("fork");
  return pid;
}

//PAGEBREAK!
// Constructors

struct cmd*
execcmd(void)
{
  struct execcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = EXEC;
  return (struct cmd*)cmd;
}

struct cmd*
redircmd(struct cmd *subcmd, char *file, char *efile, int mode, int fd)
{
  struct redircmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = REDIR;
  cmd->cmd = subcmd;
  cmd->file = file;
  cmd->efile = efile;
  cmd->mode = mode;
  cmd->fd = fd;
  return (struct cmd*)cmd;
}

struct cmd*
pipecmd(struct cmd *left, struct cmd *right)
{
  struct pipecmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = PIPE;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd*)cmd;
}

struct cmd*
listcmd(struct cmd *left, struct cmd *right)
{
  struct listcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = LIST;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd*)cmd;
}

struct cmd*
backcmd(struct cmd *subcmd)
{
  struct backcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = BACK;
  cmd->cmd = subcmd;
  return (struct cmd*)cmd;
}
//PAGEBREAK!
// Parsing

char whitespace[] = " \t\r\n\v";
char symbols[] = "<|>&;()";

int
gettoken(char **ps, char *es, char **q, char **eq)
{
  char *s;
  int ret;

  s = *ps;
  while(s < es && strchr(whitespace, *s))
    s++;
  if(q)
    *q = s;
  ret = *s;
  switch(*s){
  case 0:
    break;
  case '|':
  case '(':
  case ')':
  case ';':
  case '&':
  case '<':
    s++;
    break;
  case '>':
    s++;
    if(*s == '>'){
      ret = '+';
      s++;
    }
    break;
  default:
    ret = 'a';
    while(s < es && !strchr(whitespace, *s) && !strchr(symbols, *s))
      s++;
    break;
  }
  if(eq)
    *eq = s;

  while(s < es && strchr(whitespace, *s))
    s++;
  *ps = s;
  return ret;
}

int
peek(char **ps, char *es, char *toks)
{
  char *s;

  s = *ps;
  while(s < es && strchr(whitespace, *s))
    s++;
  *ps = s;
  return *s && strchr(toks, *s);
}

struct cmd *parseline(char**, char*);
struct cmd *parsepipe(char**, char*);
struct cmd *parseexec(char**, char*);
struct cmd *nulterminate(struct cmd*);

struct cmd*
parsecmd(char *s)
{
  char *es;
  struct cmd *cmd;

  es = s + strlen(s);
  cmd = parseline(&s, es);
  peek(&s, es, "");
  if(s != es){
    printf(2, "leftovers: %s\n", s);
    panic("syntax");
  }
  nulterminate(cmd);
  return cmd;
}

struct cmd*
parseline(char **ps, char *es)
{
  struct cmd *cmd;

  cmd = parsepipe(ps, es);
  while(peek(ps, es, "&")){
    gettoken(ps, es, 0, 0);
    cmd = backcmd(cmd);
  }
  if(peek(ps, es, ";")){
    gettoken(ps, es, 0, 0);
    cmd = listcmd(cmd, parseline(ps, es));
  }
  return cmd;
}

struct cmd*
parsepipe(char **ps, char *es)
{
  struct cmd *cmd;

  cmd = parseexec(ps, es);
  if(peek(ps, es, "|")){
    gettoken(ps, es, 0, 0);
    cmd = pipecmd(cmd, parsepipe(ps, es));
  }
  return cmd;
}

struct cmd*
parseredirs(struct cmd *cmd, char **ps, char *es)
{
  int tok;
  char *q, *eq;

  while(peek(ps, es, "<>")){
    tok = gettoken(ps, es, 0, 0);
    if(gettoken(ps, es, &q, &eq) != 'a')
      panic("missing file for redirection");
    switch(tok){
    case '<':
      cmd = redircmd(cmd, q, eq, O_RDONLY, 0);
      break;
    case '>':
      cmd = redircmd(cmd, q, eq, O_WRONLY|O_CREATE, 1);
      break;
    case '+':  // >>
      cmd = redircmd(cmd, q, eq, O_WRONLY|O_CREATE, 1);
      break;
    }
  }
  return cmd;
}

struct cmd*
parseblock(char **ps, char *es)
{
  struct cmd *cmd;

  if(!peek(ps, es, "("))
    panic("parseblock");
  gettoken(ps, es, 0, 0);
  cmd = parseline(ps, es);
  if(!peek(ps, es, ")"))
    panic("syntax - missing )");
  gettoken(ps, es, 0, 0);
  cmd = parseredirs(cmd, ps, es);
  return cmd;
}

struct cmd*
parseexec(char **ps, char *es)
{
  char *q, *eq;
  int tok, argc;
  struct execcmd *cmd;
  struct cmd *ret;

  if(peek(ps, es, "("))
    return parseblock(ps, es);

  ret = execcmd();
  cmd = (struct execcmd*)ret;

  argc = 0;
  ret = parseredirs(ret, ps, es);
  while(!peek(ps, es, "|)&;")){
    if((tok=gettoken(ps, es, &q, &eq)) == 0)
      break;
    if(tok != 'a')
      panic("syntax");
    cmd->argv[argc] = q;
    cmd->eargv[argc] = eq;
    argc++;
    if(argc >= MAXARGS)
      panic("too many args");
    ret = parseredirs(ret, ps, es);
  }
  cmd->argv[argc] = 0;
  cmd->eargv[argc] = 0;
  return ret;
}

// NUL-terminate all the counted strings.
struct cmd*
nulterminate(struct cmd *cmd)
{
  int i;
  struct backcmd *bcmd;
  struct execcmd *ecmd;
  struct listcmd *lcmd;
  struct pipecmd *pcmd;
  struct redircmd *rcmd;

  if(cmd == 0)
    return 0;

  switch(cmd->type){
  case EXEC:
    ecmd = (struct execcmd*)cmd;
    for(i=0; ecmd->argv[i]; i++)
      *ecmd->eargv[i] = 0;
    break;

  case REDIR:
    rcmd = (struct redircmd*)cmd;
    nulterminate(rcmd->cmd);
    *rcmd->efile = 0;
    break;

  case PIPE:
    pcmd = (struct pipecmd*)cmd;
    nulterminate(pcmd->left);
    nulterminate(pcmd->right);
    break;

  case LIST:
    lcmd = (struct listcmd*)cmd;
    nulterminate(lcmd->left);
    nulterminate(lcmd->right);
    break;

  case BACK:
    bcmd = (struct backcmd*)cmd;
    nulterminate(bcmd->cmd);
    break;
  }
  return cmd;
}
