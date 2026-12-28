/*
 * FH8616 Linux GPIO MCP research daemon.
 * Local newline-delimited JSON-RPC 2.0 over AF_UNIX.
 * Backend: legacy Linux /sys/class/gpio (if enabled by this kernel).
 */
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <cJSON.h>

#define DEFAULT_SOCKET "/mnt/sd/home_rover/run/gpio-mcp.sock"
#define GPIO_ROOT "/sys/class/gpio"
#define MAX_LINE 8192
#define MAX_GPIO 4095

static int env_true(const char *name) {
    const char *v = getenv(name);
    return v && (!strcmp(v,"1") || !strcmp(v,"true") || !strcmp(v,"yes"));
}
static int pin_allowed(int pin) {
    const char *list = getenv("FH_GPIO_ALLOW");
    char *copy, *tok, *save = NULL;
    if (pin < 0 || pin > MAX_GPIO) return 0;
    if (env_true("FH_GPIO_ALLOW_ALL")) return 1;
    if (!list || !*list) return 0;
    copy = strdup(list);
    if (!copy) return 0;
    for (tok = strtok_r(copy, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char *end = NULL; long n = strtol(tok, &end, 10);
        if (end && *end == 0 && n == pin) { free(copy); return 1; }
    }
    free(copy);
    return 0;
}
static int parse_pin(const cJSON *args, int *pin) {
    const cJSON *p = cJSON_GetObjectItemCaseSensitive(args, "pin");
    if (!cJSON_IsNumber(p) || p->valuedouble < 0 || p->valuedouble > MAX_GPIO ||
        (double)(int)p->valuedouble != p->valuedouble) return -1;
    *pin = p->valueint;
    return pin_allowed(*pin) ? 0 : -2;
}
static int write_text(const char *path, const char *value) {
    int fd = open(path, O_WRONLY);
    ssize_t n;
    if (fd < 0) return -1;
    n = write(fd, value, strlen(value));
    close(fd);
    return n == (ssize_t)strlen(value) ? 0 : -1;
}
static int read_text(const char *path, char *buf, size_t cap) {
    int fd = open(path, O_RDONLY); ssize_t n;
    if (fd < 0) return -1;
    n = read(fd, buf, cap - 1); close(fd);
    if (n < 0) return -1;
    buf[n] = 0;
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = 0;
    return 0;
}
static void gpio_path(char *out, size_t cap, int pin, const char *leaf) {
    snprintf(out, cap, GPIO_ROOT "/gpio%d/%s", pin, leaf);
}
static cJSON *error_obj(const cJSON *id, int code, const char *message) {
    cJSON *r = cJSON_CreateObject(), *e = cJSON_CreateObject();
    cJSON_AddStringToObject(r, "jsonrpc", "2.0");
    if (id) cJSON_AddItemToObject(r, "id", cJSON_Duplicate(id, 1));
    else cJSON_AddNullToObject(r, "id");
    cJSON_AddNumberToObject(e, "code", code);
    cJSON_AddStringToObject(e, "message", message);
    cJSON_AddItemToObject(r, "error", e);
    return r;
}
static cJSON *ok_obj(const cJSON *id, cJSON *result) {
    cJSON *r = cJSON_CreateObject();
    cJSON_AddStringToObject(r, "jsonrpc", "2.0");
    if (id) cJSON_AddItemToObject(r, "id", cJSON_Duplicate(id, 1));
    else cJSON_AddNullToObject(r, "id");
    cJSON_AddItemToObject(r, "result", result);
    return r;
}
static cJSON *tool_def(const char *name, const char *desc, const char *schema) {
    cJSON *t = cJSON_CreateObject(), *s = cJSON_Parse(schema);
    cJSON_AddStringToObject(t, "name", name);
    cJSON_AddStringToObject(t, "description", desc);
    cJSON_AddItemToObject(t, "inputSchema", s);
    return t;
}
static cJSON *tools_list(void) {
    cJSON *r = cJSON_CreateObject(), *a = cJSON_CreateArray();
    cJSON_AddItemToArray(a, tool_def("gpio.read","Read a GPIO value.",
      "{\"type\":\"object\",\"properties\":{\"pin\":{\"type\":\"integer\",\"minimum\":0}},\"required\":[\"pin\"]}"));
    cJSON_AddItemToArray(a, tool_def("gpio.write","Write 0 or 1 to an already-exported output GPIO.",
      "{\"type\":\"object\",\"properties\":{\"pin\":{\"type\":\"integer\"},\"value\":{\"type\":\"integer\",\"enum\":[0,1]}},\"required\":[\"pin\",\"value\"]}"));
    cJSON_AddItemToArray(a, tool_def("gpio.mode","Export an approved GPIO and set direction. Requires FH_GPIO_ALLOW_EXPORT=1.",
      "{\"type\":\"object\",\"properties\":{\"pin\":{\"type\":\"integer\"},\"direction\":{\"type\":\"string\",\"enum\":[\"in\",\"out\"]}},\"required\":[\"pin\",\"direction\"]}"));
    cJSON_AddItemToArray(a, tool_def("gpio.status","Read direction and value of an approved, exported GPIO.",
      "{\"type\":\"object\",\"properties\":{\"pin\":{\"type\":\"integer\"}},\"required\":[\"pin\"]}"));
    cJSON_AddItemToObject(r, "tools", a);
    return r;
}
static cJSON *call_tool(const char *name, const cJSON *args) {
    int pin, value; char path[PATH_MAX], buf[64]; const cJSON *v;
    if (parse_pin(args, &pin) != 0) return NULL;
    if (!strcmp(name, "gpio.mode")) {
        const cJSON *d = cJSON_GetObjectItemCaseSensitive(args, "direction");
        if (!cJSON_IsString(d) || (strcmp(d->valuestring,"in") && strcmp(d->valuestring,"out")) ||
            !env_true("FH_GPIO_ALLOW_EXPORT")) return NULL;
        snprintf(path,sizeof(path), GPIO_ROOT "/export");
        if (write_text(path, "" ) == 0) { /* never used: export needs a numeric payload */ }
        snprintf(buf,sizeof(buf), "%d", pin);
        if (access("/sys/class/gpio", F_OK) != 0) return NULL;
        snprintf(path,sizeof(path), GPIO_ROOT "/gpio%d", pin);
        if (access(path,F_OK) != 0) {
            snprintf(path,sizeof(path), GPIO_ROOT "/export");
            if (write_text(path,buf) != 0 && errno != EBUSY) return NULL;
        }
        gpio_path(path,sizeof(path),pin,"direction");
        if (write_text(path,d->valuestring) != 0) return NULL;
        return cJSON_CreateString("direction_set");
    }
    if (!strcmp(name, "gpio.read") || !strcmp(name, "gpio.status")) {
        gpio_path(path,sizeof(path),pin,"value");
        if (read_text(path,buf,sizeof(buf)) != 0) return NULL;
        if (!strcmp(name,"gpio.read")) return cJSON_CreateNumber(atoi(buf));
        {
            cJSON *o = cJSON_CreateObject();
            gpio_path(path,sizeof(path),pin,"direction");
            if (read_text(path,buf,sizeof(buf)) != 0) { cJSON_Delete(o); return NULL; }
            cJSON_AddStringToObject(o,"direction",buf);
            gpio_path(path,sizeof(path),pin,"value");
            if (read_text(path,buf,sizeof(buf)) != 0) { cJSON_Delete(o); return NULL; }
            cJSON_AddNumberToObject(o,"value",atoi(buf));
            return o;
        }
    }
    if (!strcmp(name, "gpio.write")) {
        v = cJSON_GetObjectItemCaseSensitive(args,"value");
        if (!cJSON_IsNumber(v) || (v->valueint != 0 && v->valueint != 1) ||
            v->valuedouble != v->valueint) return NULL;
        value = v->valueint;
        gpio_path(path,sizeof(path),pin,"direction");
        if (read_text(path,buf,sizeof(buf)) != 0 || strcmp(buf,"out")) return NULL;
        gpio_path(path,sizeof(path),pin,"value");
        if (write_text(path,value ? "1" : "0") != 0) return NULL;
        return cJSON_CreateBool(1);
    }
    return NULL;
}
static cJSON *handle(const char *line) {
    cJSON *req = cJSON_Parse(line), *params, *id, *result;
    const cJSON *method, *name, *args;
    if (!req) return error_obj(NULL,-32700,"Parse error");
    id = cJSON_GetObjectItemCaseSensitive(req,"id");
    method = cJSON_GetObjectItemCaseSensitive(req,"method");
    params = cJSON_GetObjectItemCaseSensitive(req,"params");
    if (!cJSON_IsString(cJSON_GetObjectItemCaseSensitive(req,"jsonrpc")) ||
        strcmp(cJSON_GetObjectItemCaseSensitive(req,"jsonrpc")->valuestring,"2.0") ||
        !cJSON_IsString(method)) { cJSON_Delete(req); return error_obj(id,-32600,"Invalid request"); }
    if (!strcmp(method->valuestring,"tools/list")) {
        result = tools_list(); cJSON_Delete(req); return ok_obj(id,result);
    }
    if (!strcmp(method->valuestring,"tools/call")) {
        name = cJSON_GetObjectItemCaseSensitive(params,"name");
        args = cJSON_GetObjectItemCaseSensitive(params,"arguments");
        if (!cJSON_IsString(name) || !cJSON_IsObject(args)) {
            cJSON_Delete(req); return error_obj(id,-32602,"Invalid tool arguments");
        }
        result = call_tool(name->valuestring,args);
        if (!result) { cJSON_Delete(req); return error_obj(id,-32010,"GPIO operation denied or backend unavailable"); }
        {
            cJSON *out = cJSON_CreateObject(), *content = cJSON_CreateArray(), *item = cJSON_CreateObject();
            char *printed = cJSON_PrintUnformatted(result);
            cJSON_AddStringToObject(item,"type","text");
            cJSON_AddStringToObject(item,"text",printed ? printed : "null");
            cJSON_AddItemToArray(content,item);
            cJSON_AddItemToObject(out,"content",content);
            cJSON_AddBoolToObject(out,"isError",0);
            free(printed); cJSON_Delete(result); cJSON_Delete(req);
            return ok_obj(id,out);
        }
    }
    cJSON_Delete(req);
    return error_obj(id,-32601,"Method not found");
}
int main(void) {
    const char *sockpath = getenv("FH_GPIO_SOCKET");
    int s, c; struct sockaddr_un addr; char line[MAX_LINE]; ssize_t n; size_t used;
    if (!sockpath || !*sockpath) sockpath = DEFAULT_SOCKET;
    if (strlen(sockpath) >= sizeof(addr.sun_path)) return 2;
    {
        char dir[PATH_MAX]; snprintf(dir,sizeof(dir),"%s",sockpath);
        char *slash = strrchr(dir,'/');
        if (slash) { *slash=0; mkdir(dir,0770); }
    }
    unlink(sockpath);
    s = socket(AF_UNIX,SOCK_STREAM,0); if (s < 0) return 3;
    memset(&addr,0,sizeof(addr)); addr.sun_family=AF_UNIX;
    strncpy(addr.sun_path,sockpath,sizeof(addr.sun_path)-1);
    if (bind(s,(struct sockaddr*)&addr,sizeof(addr)) || chmod(sockpath,0660) || listen(s,4)) return 4;
    for (;;) {
        c = accept(s,NULL,NULL); if (c < 0) { if(errno==EINTR) continue; break; }
        used=0;
        while ((n=read(c,line+used,sizeof(line)-used-1)) > 0) {
            ssize_t i;
            used += (size_t)n; line[used]=0;
            while ((i=0), (size_t)i < used) {
                char *nl = memchr(line,'\n',used); if (!nl) break;
                *nl=0;
                {
                    cJSON *response = handle(line); char *out = cJSON_PrintUnformatted(response);
                    if (out) { write(c,out,strlen(out)); write(c,"\n",1); free(out); }
                    cJSON_Delete(response);
                }
                {
                    size_t consumed=(size_t)(nl-line)+1;
                    memmove(line,line+consumed,used-consumed); used-=consumed; line[used]=0;
                }
            }
            if (used >= sizeof(line)-1) { used=0; break; }
        }
        close(c);
    }
    close(s); unlink(sockpath); return 0;
}
