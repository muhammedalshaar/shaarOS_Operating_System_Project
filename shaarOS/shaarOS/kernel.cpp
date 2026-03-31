void outb(unsigned short port, unsigned char val) { asm volatile ( "outb %0, %1" : : "a"(val), "Nd"(port) ); }
unsigned char inb(unsigned short port) { unsigned char ret; asm volatile ( "inb %1, %0" : "=a"(ret) : "Nd"(port) ); return ret; }
void outw(unsigned short port, unsigned short val) { asm volatile ( "outw %0, %1" : : "a"(val), "Nd"(port) ); }

struct multiboot_info { unsigned int flags; unsigned int mem_lower; unsigned int mem_upper; unsigned int boot_device; unsigned int cmdline; unsigned int mods_count; unsigned int mods_addr; unsigned int num; unsigned int size; unsigned int addr; unsigned int shndx; unsigned int mmap_length; unsigned int mmap_addr; unsigned int drives_length; unsigned int drives_addr; unsigned int config_table; unsigned int boot_loader_name; unsigned int apm_table; unsigned int vbe_control_info; unsigned int vbe_mode_info; unsigned short vbe_mode; unsigned short vbe_interface_seg; unsigned short vbe_interface_off; unsigned short vbe_interface_len; unsigned long long framebuffer_addr; unsigned int framebuffer_pitch; unsigned int framebuffer_width; unsigned int framebuffer_height; unsigned char framebuffer_bpp; unsigned char framebuffer_type; };

unsigned int* framebuffer; unsigned int screen_width; unsigned int screen_height; unsigned int screen_pitch;
unsigned int backbuffer[1024 * 768]; 
unsigned int wallpaper_buffer[1024 * 768]; 
unsigned int paint_canvas[360 * 260]; 
unsigned int current_paint_color = 0x00222222; 
bool dark_mode = true;

void put_pixel(int x, int y, unsigned int color) { if (x >= 0 && x < (int)screen_width && y >= 0 && y < (int)screen_height) backbuffer[y * screen_width + x] = color; }

unsigned int blend_pixel(unsigned int bg_color, unsigned int fg_color) {
    unsigned char alpha = (fg_color >> 24) & 0xFF; 
    if (alpha == 255) return (fg_color & 0xFFFFFF);
    if (alpha == 0) return bg_color;
    
    unsigned char rb_fg = (fg_color >> 16) & 0xFF; unsigned char gb_fg = (fg_color >> 8) & 0xFF; unsigned char bb_fg = fg_color & 0xFF;
    unsigned char rb_bg = (bg_color >> 16) & 0xFF; unsigned char gb_bg = (bg_color >> 8) & 0xFF; unsigned char bb_bg = bg_color & 0xFF;

    unsigned char rb_final = ((rb_fg * alpha) + (rb_bg * (255 - alpha))) >> 8;
    unsigned char gb_final = ((gb_fg * alpha) + (gb_bg * (255 - alpha))) >> 8;
    unsigned char bb_final = ((bb_fg * alpha) + (bb_bg * (255 - alpha))) >> 8;
    
    return (rb_final << 16) | (gb_final << 8) | bb_final;
}

void put_pixel_alpha(int x, int y, unsigned int fg_color) {
    if (x >= 0 && x < (int)screen_width && y >= 0 && y < (int)screen_height) {
        unsigned int bg_color = backbuffer[y * screen_width + x];
        backbuffer[y * screen_width + x] = blend_pixel(bg_color, fg_color);
    }
}

void draw_bmp_pixel_art(int start_x, int start_y, unsigned char* bmp_data, int width, int height) {
    int data_offset = 54;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int pixel_index = data_offset + ((height - 1 - y) * width + x) * 4;
            unsigned char b = bmp_data[pixel_index]; unsigned char g = bmp_data[pixel_index + 1]; unsigned char r = bmp_data[pixel_index + 2]; unsigned char a = bmp_data[pixel_index + 3];
            unsigned int color = (a << 24) | (r << 16) | (g << 8) | b;
            put_pixel_alpha(start_x + x, start_y + y, color);
        }
    }
}

void swap_buffers() { for (int i = 0; i < 1024 * 768; i++) framebuffer[i] = backbuffer[i]; } 
void draw_rect(int start_x, int start_y, int width, int height, unsigned int color) { for (int y = start_y; y < start_y + height; y++) for (int x = start_x; x < start_x + width; x++) put_pixel(x, y, color); }
void sleep(int duration) { for(volatile int i=0; i < duration * 100000; i++); }

void init_wallpaper_bliss_pixel() {
    unsigned int top_color = dark_mode ? 0x000F172A : 0x003B82F6;
    unsigned int bottom_color = dark_mode ? 0x001E293B : 0x0060A5FA;
    for (int y = 0; y < 768; y++) {
        for (int x = 0; x < 1024; x++) {
            unsigned char r = (((top_color >> 16) & 0xFF) * (768 - y) + ((bottom_color >> 16) & 0xFF) * y) / 768;
            unsigned char g = (((top_color >> 8) & 0xFF) * (768 - y) + ((bottom_color >> 8) & 0xFF) * y) / 768;
            unsigned char b = ((top_color & 0xFF) * (768 - y) + (bottom_color & 0xFF) * y) / 768;
            wallpaper_buffer[y * 1024 + x] = (r << 16) | (g << 8) | b;
        }
    }
}
void update_wallpaper() { init_wallpaper_bliss_pixel(); }
void init_system_graphics() { update_wallpaper(); for(int i=0; i < 360*260; i++) paint_canvas[i] = 0x00F8FAFC; }

unsigned char bcd_to_binary(unsigned char bcd) { return (bcd & 0x0F) + ((bcd / 16) * 10); }
int current_hour = 0, current_min = 0;
void update_time_data() { outb(0x70, 0x04); current_hour = bcd_to_binary(inb(0x71)); outb(0x70, 0x02); current_min = bcd_to_binary(inb(0x71)); current_hour = (current_hour + 3) % 24; }
unsigned long long font[128] = {0};
void init_font() { font['A'] = 0x3C667E6666666600; font['B'] = 0x7C66667C66667C00; font['C'] = 0x3C66606060663C00; font['D'] = 0x7C66666666667C00; font['E'] = 0x7E60607C60607E00; font['F'] = 0x7E60607C60606000; font['G'] = 0x3C66606E66663C00; font['H'] = 0x66667E6666666600; font['I'] = 0x3C18181818183C00; font['J'] = 0x0606060606663C00; font['K'] = 0xC6CCD8F0D8CCC600; font['L'] = 0x6060606060607E00; font['M'] = 0x667E7E6666666600; font['N'] = 0x66767E7E6E666600; font['O'] = 0x3C66666666663C00; font['P'] = 0x7E66667E60606000; font['Q'] = 0x3C6666666A663C02; font['R'] = 0x7C66667C6C666600; font['S'] = 0x3C60603C06063C00; font['T'] = 0x7E18181818181800; font['U'] = 0x6666666666663C00; font['V'] = 0x66666666663C1800; font['W'] = 0x6666667E7E666600; font['X'] = 0x66663C183C666600; font['Y'] = 0x6666663E06063C00; font['Z'] = 0x7E060C1830607E00; font['a'] = 0x00003C063E663E00; font['b'] = 0x60607C6666667C00; font['c'] = 0x00003C6060603C00; font['d'] = 0x00063E6666663E00; font['e'] = 0x00003C667E603C00; font['f'] = 0x1C207C2020202000; font['g'] = 0x00003C66663E063C; font['h'] = 0x6060766666666600; font['i'] = 0x1800181818181800; font['j'] = 0x0C000C0C0C0C0C38; font['k'] = 0x6060666C786C6600; font['l'] = 3818181818183800; font['m'] = 0x0000667F7F6B6300; font['n'] = 0x0000666666666600; font['o'] = 0x00003C6666663C00; font['p'] = 0x00006E66667E6060; font['q'] = 0x00003E66663E0606; font['r'] = 0x00003E6660606000; font['s'] = 0x00003C603C063C00; font['t'] = 0x103E101010100E00; font['u'] = 0x0000666666663C00; font['v'] = 0x00006666663C1800; font['w'] = 0x0000636B7F7F6600; font['x'] = 0x0000663C183C6600; font['y'] = 0x000066663E063C00; font['z'] = 0x00007E0C18307E00; font['0'] = 0x3C66666666663C00; font['1'] = 0x1838181818187E00; font['2'] = 0x3C66060C18307E00; font['3'] = 0x3C66061C06663C00; font['4'] = 0x0C1C2C4C7E0C0C00; font['5'] = 0x7E607C0606663C00; font['6'] = 0x3C66607C66663C00; font['7'] = 0x7E060C1830303000; font['8'] = 0x3C66663C66663C00; font['9'] = 0x3C66663E06663C00; font[' '] = 0x0000000000000000; font['+'] = 0x0018187E18180000; font['-'] = 0x0000007E00000000; font['='] = 0x00007E007E000000; font['*'] = 0x000054387C385400; font['/'] = 0x00060C1830600000; font['!'] = 0x1818181800181800; font[':'] = 0x0018180018180000; font['@'] = 0x3C666E6E603C0000; font['~'] = 0x003A6E0000000000; font['#'] = 0x247E247E24000000; font['_'] = 0x000000000000FF00; font['>'] = 0x4020100810204000; font['.'] = 0x0000000000181800; font['['] = 0x1C10101010101C00; font[']'] = 0x3808080808083800; font['<'] = 0x0C18306030180C00; }
void draw_char(int x, int y, char c, unsigned int color) { if(!font[(unsigned char)c]) return; unsigned long long bitmap = font[(unsigned char)c]; for (int i = 0; i < 8; i++) { unsigned char row = (bitmap >> (8 * (7 - i))) & 0xFF; for (int j = 0; j < 8; j++) if (row & (1 << (7 - j))) { put_pixel(x+j*2, y+i*2, color); put_pixel(x+j*2+1, y+i*2, color); put_pixel(x+j*2, y+i*2+1, color); put_pixel(x+j*2+1, y+i*2+1, color); } } }
void draw_string(int x, int y, const char* str, unsigned int color) { while (*str) { draw_char(x, y, *str, color); x += 16; str++; } }
void strcpy_custom(char* dest, const char* src) { while(*src) { *dest++ = *src++; } *dest = '\0'; }

#define MAX_VFS 30
struct VFile { bool in_use; bool is_dir; int parent_id; char name[8]; char content[500]; int len; };
VFile vfs[MAX_VFS]; int current_dir = -1; int selected_file = -1; int active_notepad_file = -1; int new_f_counter = 1;

void vfs_add(bool is_dir) { for(int i=0; i<MAX_VFS; i++) { if(!vfs[i].in_use) { vfs[i].in_use = true; vfs[i].is_dir = is_dir; vfs[i].parent_id = current_dir; vfs[i].len = 0; vfs[i].content[0] = '\0'; vfs[i].name[0] = is_dir ? 'D' : 'F'; vfs[i].name[1] = 'r'; vfs[i].name[2] = '0' + new_f_counter; vfs[i].name[3] = '\0'; new_f_counter++; if(new_f_counter > 9) new_f_counter = 1; return; } } }
void get_full_path(int dir_id, char* out_path) { if (dir_id == -1) { strcpy_custom(out_path, "Root/"); return; } int path_ids[10]; int depth = 0; int curr = dir_id; while (curr != -1 && depth < 10) { path_ids[depth++] = curr; curr = vfs[curr].parent_id; } int idx = 0; const char* r = "Root/"; while(r[idx]) { out_path[idx] = r[idx]; idx++; } for (int i = depth - 1; i >= 0; i--) { int fid = path_ids[i]; int j = 0; while (vfs[fid].name[j]) { out_path[idx++] = vfs[fid].name[j++]; } out_path[idx++] = '/'; } out_path[idx] = '\0'; }

int snake_x[100], snake_y[100]; int snake_len = 3; int snake_dir = 1; int food_x = 15, food_y = 10; bool game_over = false; int score = 0;
void reset_snake() { snake_len = 3; snake_dir = 1; score = 0; game_over = false; snake_x[0] = 5; snake_y[0] = 5; snake_x[1] = 4; snake_y[1] = 5; snake_x[2] = 3; snake_y[2] = 5; food_x = 20; food_y = 15; }

bool app_open[9] = {false}; int focused_app = 0; bool ui_needs_redraw = true; bool start_menu_open = false; bool is_dragging = false; int drag_off_x = 0, drag_off_y = 0;
const char* app_names[] = {"", "Shell", "Explorer", "About", "Math", "Writer", "Stats", "Art", "Snake"};
int win_x[9] = {0, 150, 200, 300, 450, 250, 350, 250, 280}; int win_y[9] = {0, 100, 120, 150, 100, 140, 200, 80, 120};
int win_w[9] = {0, 600, 500, 360, 300, 500, 400, 400, 400}; int win_h[9] = {0, 400, 350, 220, 400, 350, 250, 360, 360}; 
char term_log[10][60]; int log_count = 0; char cmd_buf[50]; int cmd_idx = 0;

void term_print(const char* str) { if (log_count < 10) { int j=0; while(str[j]) { term_log[log_count][j] = str[j]; j++; } term_log[log_count][j] = '\0'; log_count++; } else { for(int i=0; i<9; i++) { int j=0; while(term_log[i+1][j]) { term_log[i][j] = term_log[i+1][j]; j++; } term_log[i][j] = '\0'; } int k=0; while(str[k]) { term_log[9][k] = str[k]; k++; } term_log[9][k] = '\0'; } }
void reset_terminal() { log_count = 0; cmd_idx = 0; cmd_buf[0] = '\0'; term_print("MuhammadOS Kernel Shell v2.0"); }
char note_buf[500]; int note_idx = 0; char c_dsp[20]="0"; int c_v1=0; char c_op=0; bool c_nw=true;
void p_calc(char b) { if(b>='0'&&b<='9'){if(c_nw){c_dsp[0]=b;c_dsp[1]='\0';c_nw=false;}else{int l=0;while(c_dsp[l])l++;if(l<9){c_dsp[l]=b;c_dsp[l+1]='\0';}}} else if(b=='C'){c_v1=0;c_op=0;c_nw=true;c_dsp[0]='0';c_dsp[1]='\0';} else if(b=='+'||b=='-'||b=='*'||b=='/'){int v=0;for(int i=0;c_dsp[i];i++)if(c_dsp[i]!='-')v=v*10+(c_dsp[i]-'0');if(c_dsp[0]=='-')v=-v;c_v1=v;c_op=b;c_nw=true;} else if(b=='='){ int v=0;for(int i=0;c_dsp[i];i++)if(c_dsp[i]!='-')v=v*10+(c_dsp[i]-'0');if(c_dsp[0]=='-')v=-v; int r=0; if(c_op=='+')r=c_v1+v;if(c_op=='-')r=c_v1-v;if(c_op=='*')r=c_v1*v;if(c_op=='/'){if(v==0){c_dsp[0]='E';c_dsp[1]='\0';c_nw=true;c_op=0;return;}r=c_v1/v;} if(r==0){c_dsp[0]='0';c_dsp[1]='\0';}else{int t=r,i=0;bool n=false;if(t<0){n=true;t=-t;}char rv[20];while(t>0){rv[i++]=(t%10)+'0';t/=10;}if(n)rv[i++]='-';for(int j=0;j<i;j++)c_dsp[j]=rv[i-1-j];c_dsp[i]='\0';} c_nw=true;c_op=0; } }

void draw_window_frame(int id, const char* title, unsigned int bg_color) { 
    int x = win_x[id], y = win_y[id], w = win_w[id], h = win_h[id]; 
    unsigned int title_c = (focused_app == id) ? (dark_mode ? 0x00334155 : 0x002563EB) : (dark_mode ? 0x001E293B : 0x0094A3B8);
    draw_rect(x, y, w, h, bg_color); 
    draw_rect(x, y, w, 32, title_c); 
    draw_rect(x + w - 30, y + 6, 20, 20, 0x00EF4444); 
    draw_string(x + w - 24, y + 8, "X", 0x00FFFFFF); 
    draw_string(x + 12, y + 8, title, 0x00F1F5F9); 
}

void show_desktop() {
    for (int i = 0; i < 1024 * 768; i++) backbuffer[i] = wallpaper_buffer[i]; 
    int col1_x = 40, col2_x = 140; unsigned int txt_c = 0x00F1F5F9;
    draw_rect(col1_x, 40, 60, 50, 0x000F172A); draw_rect(col1_x, 40, 60, 10, 0x00384455); draw_char(col1_x+22, 60, '>', 0x0010B981); draw_string(col1_x-15, 100, "Shell", txt_c);
    draw_rect(col1_x, 160, 60, 45, 0x00F59E0B); draw_rect(col1_x, 160, 25, 10, 0x00D97706); draw_string(col1_x-25, 220, "Explorer", txt_c);
    draw_rect(col1_x, 280, 60, 50, 0x0064748B); draw_rect(col1_x+10, 290, 40, 10, 0x00F8FAFC); draw_string(col1_x-5, 340, "Math", txt_c);
    draw_rect(col1_x, 400, 60, 50, 0x00F8FAFC); draw_rect(col1_x, 400, 60, 8, 0x003B82F6); draw_string(col1_x-10, 460, "Writer", txt_c);
    draw_rect(col2_x, 40, 60, 50, 0x00334155); draw_rect(col2_x+10, 55, 40, 30, 0x000F172A); draw_rect(col2_x+15, 65, 5, 15, 0x00EF4444); draw_rect(col2_x+25, 60, 5, 20, 0x0010B981); draw_rect(col2_x+35, 70, 5, 10, 0x003B82F6); draw_string(col2_x-5, 100, "Stats", txt_c);
    draw_rect(col2_x, 160, 60, 50, 0x00F8FAFC); draw_rect(col2_x+10, 170, 40, 30, 0x00E2E8F0); draw_rect(col2_x+15, 175, 10, 10, 0x00EF4444); draw_rect(col2_x+30, 185, 10, 10, 0x003B82F6); draw_string(col2_x-5, 220, "Art", txt_c);
    draw_rect(col2_x, 280, 60, 50, 0x001E293B); draw_rect(col2_x+10, 295, 40, 15, 0x0010B981); draw_string(col2_x-5, 340, "Snake", txt_c);
}

void show_terminal() { 
    draw_window_frame(1, "System Shell", 0x000F172A); 
    int x = win_x[1], y = win_y[1]; 
    for(int i=0; i<log_count; i++) draw_string(x + 12, y + 40 + (i*20), term_log[i], 0x0094A3B8); 
    draw_string(x + 12, y + 40 + (log_count*20), "> ", 0x0010B981); 
    draw_string(x + 44, y + 40 + (log_count*20), cmd_buf, 0x00F8FAFC); 
}

void show_files() { 
    unsigned int win_bg = dark_mode ? 0x001E293B : 0x00F8FAFC;
    unsigned int item_c = dark_mode ? 0x00334155 : 0x00E2E8F0;
    unsigned int text_c = dark_mode ? 0x00F1F5F9 : 0x001E293B;
    draw_window_frame(2, "File Explorer", win_bg); 
    int x = win_x[2], y = win_y[2]; 
    draw_rect(x, y+32, win_w[2], 42, dark_mode ? 0x000F172A : 0x00CBD5E1); 
    unsigned int btn_c = 0x00475569;
    draw_rect(x+10, y+38, 65, 30, btn_c); draw_string(x+15, y+45, "Dir+", 0x00FFFFFF); 
    draw_rect(x+85, y+38, 65, 30, btn_c); draw_string(x+90, y+45, "File", 0x00FFFFFF); 
    draw_rect(x+160, y+38, 65, 30, 0x00B91C1C); draw_string(x+165, y+45, "Del", 0x00FFFFFF); 
    draw_rect(x+235, y+38, 65, 30, 0x00059669); draw_string(x+240, y+45, "Run", 0x00FFFFFF); 
    draw_rect(x+310, y+38, 90, 30, 0x002563EB); draw_string(x+315, y+45, "Back", 0x00FFFFFF); 
    char path_str[100]; get_full_path(current_dir, path_str); 
    draw_string(x+12, y+85, path_str, 0x0064748B); 
    int start_x = x + 30; int start_y = y + 115; int draw_idx = 0; 
    for(int i=0; i<MAX_VFS; i++) { 
        if(vfs[i].in_use && vfs[i].parent_id == current_dir) { 
            int fx = start_x + (draw_idx % 5) * 85; int fy = start_y + (draw_idx / 5) * 90; 
            if(selected_file == i) draw_rect(fx-5, fy-5, 65, 80, 0x003B82F6); 
            if(vfs[i].is_dir) draw_rect(fx, fy, 55, 40, 0x00F59E0B); else draw_rect(fx, fy, 45, 55, item_c); 
            draw_string(fx, fy+60, vfs[i].name, text_c); draw_idx++; 
        } 
    } 
}

void show_about() { 
    draw_window_frame(3, "System Info", 0x000F172A); 
    int x = win_x[3], y = win_y[3]; 
    draw_string(x + 25, y + 65, "Muhammad OS v2.0", 0x0010B981); 
    draw_string(x + 25, y + 105, "Kastamonu University", 0x003B82F6); 
    draw_string(x + 25, y + 145, "C++ Microkernel", 0x00F1F5F9); 
}

void show_calc() { 
    draw_window_frame(4, "Math Tools", 0x001E293B); 
    int x = win_x[4], y = win_y[4]; 
    draw_rect(x+20, y+55, 260, 60, 0x000F172A); 
    draw_string(x+35, y+75, c_dsp, 0x0010B981); 
    unsigned int bc = 0x00334155; 
    draw_rect(x+20,y+135,50,50,bc); draw_char(x+37,y+152,'7',0xFFFFFF); 
    draw_rect(x+90,y+135,50,50,bc); draw_char(x+107,y+152,'8',0xFFFFFF); 
    draw_rect(x+160,y+135,50,50,bc); draw_char(x+177,y+152,'9',0xFFFFFF); 
    draw_rect(x+230,y+135,50,50,0x00D97706); draw_char(x+247,y+152,'/',0xFFFFFF); 
    draw_rect(x+20,y+205,50,50,bc); draw_char(x+37,y+222,'4',0xFFFFFF); 
    draw_rect(x+90,y+205,50,50,bc); draw_char(x+107,y+222,'5',0xFFFFFF); 
    draw_rect(x+160,y+205,50,50,bc); draw_char(x+177,y+222,'6',0xFFFFFF); 
    draw_rect(x+230,y+205,50,50,0x00D97706); draw_char(x+247,y+222,'*',0xFFFFFF); 
    draw_rect(x+20,y+345,50,50,0x00EF4444); draw_char(x+37,y+362,'C',0xFFFFFF); 
    draw_rect(x+160,y+345,50,50,0x002563EB); draw_char(x+177,y+362,'=',0xFFFFFF); 
}

void show_notepad() { 
    unsigned int win_bg = dark_mode ? 0x000F172A : 0x00FFFFFF;
    unsigned int text_c = dark_mode ? 0x00F8FAFC : 0x001E293B;
    draw_window_frame(5, "Writer", win_bg); 
    int x = win_x[5], y = win_y[5]; int cx = x + 15, cy = y + 45; 
    for(int i=0; i<note_idx; i++) { 
        if (note_buf[i] == '\n' || cx > x + win_w[5] - 25) { cy += 22; cx = x + 15; } 
        if (note_buf[i] != '\n') { draw_char(cx, cy, note_buf[i], text_c); cx += 16; } 
    } 
    if (focused_app == 5) draw_rect(cx, cy, 12, 18, 0x003B82F6); 
}

void show_sysmon() { 
    draw_window_frame(6, "Performance", 0x000F172A); 
    int x = win_x[6], y = win_y[6]; 
    draw_string(x+25, y+60, "Load   : Low", 0x0010B981); 
    draw_string(x+25, y+100, "Memory : 14 MB", 0x003B82F6); 
    draw_string(x+25, y+140, "Status : Running", 0x00F59E0B); 
    int p_count = 1; for(int i=1; i<=8; i++) if(app_open[i]) p_count++; 
    char p_str[] = "Tasks  : 0"; p_str[9] = p_count + '0'; 
    draw_string(x+25, y+180, p_str, 0x00F1F5F9); 
}

void show_paint() { 
    draw_window_frame(7, "Art Studio", 0x00334155); 
    int x = win_x[7], y = win_y[7]; 
    draw_rect(x+20, y+45, 360, 260, 0x00F8FAFC); 
    for(int py=0; py<260; py++) for(int px=0; px<360; px++) put_pixel(x+20+px, y+45+py, paint_canvas[py*360 + px]); 
    int ty = y + 315; 
    draw_rect(x+20, ty, 40, 40, 0x001E293B); 
    draw_rect(x+70, ty, 40, 40, 0x00EF4444); 
    draw_rect(x+120, ty, 40, 40, 0x003B82F6); 
    draw_rect(x+170, ty, 100, 40, 0x00F8FAFC); draw_string(x+185, ty+12, "Eraser", 0x001E293B); 
}

void show_snake() { 
    draw_window_frame(8, "Snake Retro", 0x000F172A); 
    int x = win_x[8], y = win_y[8]; 
    draw_rect(x+12, y+45, 376, 276, 0x001E293B); 
    if (game_over) { draw_string(x + 130, y + 160, "CRASHED", 0x00EF4444); draw_string(x + 95, y + 210, "Click to Retry", 0x00F1F5F9); } 
    else { 
        draw_rect(x + 12 + food_x*10, y + 45 + food_y*10, 10, 10, 0x00EF4444); 
        for (int i = 0; i < snake_len; i++) draw_rect(x + 12 + snake_x[i]*10, y + 45 + snake_y[i]*10, 10, 10, (i == 0) ? 0x0010B981 : 0x00059669); 
    } 
    char s_str[] = "Pts: 000"; s_str[5]=(score/100)%10+'0'; s_str[6]=(score/10)%10+'0'; s_str[7]=score%10+'0'; draw_string(x+15, y+330, s_str, 0x00F1F5F9); 
}

void render_ui() {
    show_desktop();
    for (int i = 1; i <= 8; i++) if (app_open[i] && focused_app != i) {
        if (i==1) show_terminal(); else if (i==2) show_files(); else if (i==3) show_about(); else if (i==4) show_calc(); else if (i==5) show_notepad(); else if (i==6) show_sysmon(); else if (i==7) show_paint(); else if (i==8) show_snake();
    }
    if (focused_app > 0 && app_open[focused_app]) {
        int i = focused_app;
        if (i==1) show_terminal(); else if (i==2) show_files(); else if (i==3) show_about(); else if (i==4) show_calc(); else if (i==5) show_notepad(); else if (i==6) show_sysmon(); else if (i==7) show_paint(); else if (i==8) show_snake();
    }
    draw_rect(0, screen_height - 48, screen_width, 48, dark_mode ? 0x000F172A : 0x00F1F5F9); 
    draw_rect(5, screen_height - 43, 85, 38, 0x002563EB); 
    draw_string(18, screen_height - 31, "Menu", 0x00FFFFFF); 
    int tb_x = 100;
    for (int i = 1; i <= 8; i++) if (app_open[i]) {
        draw_rect(tb_x, screen_height - 43, 95, 38, (focused_app == i) ? (dark_mode ? 0x00334155 : 0x00CBD5E1) : (dark_mode ? 0x001E293B : 0x00E2E8F0));
        draw_string(tb_x+8, screen_height - 31, app_names[i], dark_mode ? 0x00F1F5F9 : 0x001E293B); tb_x += 105;
    }
    update_time_data(); char t_str[] = "00:00"; t_str[0]=(current_hour/10)+'0'; t_str[1]=(current_hour%10)+'0'; t_str[3]=(current_min/10)+'0'; t_str[4]=(current_min%10)+'0';
    draw_string(screen_width - 100, screen_height - 31, t_str, dark_mode ? 0x0010B981 : 0x001E293B);
    if (start_menu_open) {
        draw_rect(5, screen_height - 185, 180, 135, dark_mode ? 0x001E293B : 0x00F8FAFC);
        draw_rect(5, screen_height - 185, 180, 32, 0x002563EB); 
        draw_string(15, screen_height - 176, "User OS", 0x00FFFFFF);
        draw_string(25, screen_height - 140, "Info", dark_mode ? 0x00F1F5F9 : 0x001E293B);
        draw_string(25, screen_height - 110, "Theme", 0x00F59E0B);
        draw_string(25, screen_height - 80, "Exit", 0x00EF4444);
    }
}

int mouse_x = 400, mouse_y = 300; unsigned int mouse_bg_backup[11 * 16]; 
const char mouse_ptr[] = {1,0,0,0,0,0,0,0,0,0,0, 1,1,0,0,0,0,0,0,0,0,0, 1,2,1,0,0,0,0,0,0,0,0, 1,2,2,1,0,0,0,0,0,0,0, 1,2,2,2,1,0,0,0,0,0,0, 1,2,2,2,2,1,0,0,0,0,0, 1,2,2,2,2,2,1,0,0,0,0, 1,2,2,2,2,2,2,1,0,0,0, 1,2,2,2,2,2,2,2,1,0,0, 1,2,2,2,2,2,2,2,2,1,0, 1,2,2,2,2,1,1,1,1,1,1, 1,2,2,1,2,1,0,0,0,0,0, 1,2,1,0,1,2,1,0,0,0,0, 1,1,0,0,1,2,1,0,0,0,0, 1,0,0,0,0,1,2,1,0,0,0, 0,0,0,0,0,1,1,0,0,0,0};
void save_mouse_bg(int mx, int my) { for(int y=0; y<16; y++) for(int x=0; x<11; x++) if(mx+x < (int)screen_width && my+y < (int)screen_height) mouse_bg_backup[y*11 + x] = framebuffer[(my+y)*(screen_pitch/4) + (mx+x)]; }
void restore_mouse_bg(int mx, int my) { for(int y=0; y<16; y++) for(int x=0; x<11; x++) if(mx+x < (int)screen_width && my+y < (int)screen_height) framebuffer[(my+y)*(screen_pitch/4) + (mx+x)] = mouse_bg_backup[y*11 + x]; }
void draw_mouse_direct(int mx, int my) { for(int y=0; y<16; y++) for(int x=0; x<11; x++) if(mx+x < (int)screen_width && my+y < (int)screen_height) { if(mouse_ptr[y*11+x]==1) framebuffer[(my+y)*(screen_pitch/4)+(mx+x)]=0x0; else if(mouse_ptr[y*11+x]==2) framebuffer[(my+y)*(screen_pitch/4)+(mx+x)]=0x0010B981; } }
int mouse_cycle = 0; char mouse_byte[3]; bool mouse_was_down = false;
void mouse_wait(unsigned char type) { int timeout = 100000; if(type == 0) while(timeout--) { if((inb(0x64) & 1) == 1) return; } else while(timeout--) { if((inb(0x64) & 2) == 0) return; } }
void mouse_write(unsigned char write) { mouse_wait(1); outb(0x64, 0xD4); mouse_wait(1); outb(0x60, write); }
unsigned char mouse_read() { mouse_wait(0); return inb(0x60); }
void init_mouse() { mouse_wait(1); outb(0x64, 0xA8); mouse_wait(1); outb(0x64, 0x20); unsigned char status; mouse_wait(0); status = (inb(0x60) | 2); mouse_wait(1); outb(0x64, 0x60); mouse_wait(1); outb(0x60, status); mouse_write(0xF6); mouse_read(); mouse_write(0xF4); mouse_read(); }
const char scancode_map[] = { 0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ' };

void handle_input() {
    unsigned char status = inb(0x64);
    if (status & 1) { 
        if (status & 0x20) { 
            char b = inb(0x60); if (mouse_cycle == 0 && !(b & 0x08)) return; mouse_byte[mouse_cycle++] = b;
            if (mouse_cycle == 3) {
                mouse_cycle = 0; int dx = mouse_byte[1]; int dy = mouse_byte[2];
                if (mouse_byte[0] & 0x10) dx |= 0xFFFFFF00; if (mouse_byte[0] & 0x20) dy |= 0xFFFFFF00;
                mouse_x += dx; mouse_y -= dy;
                if(mouse_x < 0) { mouse_x = 0; } if(mouse_x > (int)screen_width - 11) { mouse_x = screen_width - 11; } 
                if(mouse_y < 0) { mouse_y = 0; } if(mouse_y > (int)screen_height - 16) { mouse_y = screen_height - 16; } 
                if (mouse_byte[0] & 1) { 
                    if (!mouse_was_down) {
                        mouse_was_down = true; bool click_handled = false;
                        if (mouse_y >= (int)screen_height - 50) {
                            if (mouse_x >= 0 && mouse_x <= 90) { start_menu_open = !start_menu_open; ui_needs_redraw = true; click_handled = true; }
                            else { int tb_x = 100; for (int i = 1; i <= 8; i++) { if (app_open[i]) { if (mouse_x >= tb_x && mouse_x <= tb_x + 90) { focused_app = i; ui_needs_redraw = true; click_handled = true; break; } tb_x += 105; } } }
                        }
                        else if (start_menu_open) {
                            if (mouse_x >= 0 && mouse_x <= 180 && mouse_y >= (int)screen_height - 180 && mouse_y < (int)screen_height - 50) {
                                if (mouse_y >= (int)screen_height - 140 && mouse_y < (int)screen_height - 110) { app_open[3] = true; focused_app = 3; start_menu_open = false; ui_needs_redraw = true; }
                                else if (mouse_y >= (int)screen_height - 110 && mouse_y < (int)screen_height - 80) { dark_mode = !dark_mode; init_wallpaper_bliss_pixel(); start_menu_open = false; ui_needs_redraw = true; }
                                else if (mouse_y >= (int)screen_height - 80) { outw(0x604, 0x2000); asm volatile("cli; hlt"); }
                            } else { start_menu_open = false; ui_needs_redraw = true; } click_handled = true;
                        }
                        if (!click_handled && focused_app > 0 && app_open[focused_app]) {
                            int f = focused_app;
                            if (mouse_x >= win_x[f] + win_w[f] - 30 && mouse_x <= win_x[f] + win_w[f] - 10 && mouse_y >= win_y[f] + 6 && mouse_y <= win_y[f] + 26) { app_open[f] = false; focused_app = 0; ui_needs_redraw = true; click_handled = true; if (f == 7) { for(int i=0; i<360*260; i++) paint_canvas[i] = 0x00F8FAFC; } }
                            else if (mouse_y >= win_y[f] && mouse_y <= win_y[f] + 32 && mouse_x >= win_x[f] && mouse_x <= win_x[f] + win_w[f]) { is_dragging = true; drag_off_x = mouse_x - win_x[f]; drag_off_y = mouse_y - win_y[f]; click_handled = true; }
                            else if (f == 4 && mouse_y >= win_y[4] + 30) { int cx = win_x[4], cy = win_y[4]; if (mouse_y >= cy+135 && mouse_y <= cy+185) { if (mouse_x >= cx+20 && mouse_x <= cx+70) p_calc('7'); if (mouse_x >= cx+90 && mouse_x <= cx+140) p_calc('8'); if (mouse_x >= cx+160 && mouse_x <= cx+210) p_calc('9'); if (mouse_x >= cx+230 && mouse_x <= cx+280) p_calc('/'); } else if (mouse_y >= cy+205 && mouse_y <= cy+255) { if (mouse_x >= cx+20 && mouse_x <= cx+70) p_calc('4'); if (mouse_x >= cx+90 && mouse_x <= cx+140) p_calc('5'); if (mouse_x >= cx+160 && mouse_x <= cx+210) p_calc('6'); if (mouse_x >= cx+230 && mouse_x <= cx+280) p_calc('*'); } else if (mouse_y >= cy+275 && mouse_y <= cy+325) { if (mouse_x >= cx+20 && mouse_x <= cx+70) p_calc('1'); if (mouse_x >= cx+90 && mouse_x <= cx+140) p_calc('2'); if (mouse_x >= cx+160 && mouse_x <= cx+210) p_calc('3'); if (mouse_x >= cx+230 && mouse_x <= cx+280) p_calc('-'); } else if (mouse_y >= cy+345 && mouse_y <= cy+395) { if (mouse_x >= cx+20 && mouse_x <= cx+70) p_calc('C'); if (mouse_x >= cx+90 && mouse_x <= cx+140) p_calc('0'); if (mouse_x >= cx+160 && mouse_x <= cx+210) p_calc('='); if (mouse_x >= cx+230 && mouse_x <= cx+280) p_calc('+'); } ui_needs_redraw = true; click_handled = true; }
                            else if (f == 7 && mouse_y >= win_y[7] + 315 && mouse_y <= win_y[7] + 355) { int cx = win_x[7]; if(mouse_x >= cx+20 && mouse_x <= cx+60) current_paint_color = 0x001E293B; else if(mouse_x >= cx+70 && mouse_x <= cx+110) current_paint_color = 0x00EF4444; else if(mouse_x >= cx+120 && mouse_x <= cx+160) current_paint_color = 0x003B82F6; else if(mouse_x >= cx+170 && mouse_x <= cx+270) current_paint_color = 0x00F8FAFC; ui_needs_redraw = true; click_handled = true; }
                            else if (f == 2 && mouse_y >= win_y[2] + 38 && mouse_y <= win_y[2] + 68) { int cx = win_x[2]; if(mouse_x >= cx+10 && mouse_x <= cx+75) { vfs_add(true); } else if(mouse_x >= cx+85 && mouse_x <= cx+150) { vfs_add(false); } else if(mouse_x >= cx+160 && mouse_x <= cx+225) { if(selected_file != -1) { vfs[selected_file].in_use = false; selected_file = -1; } } else if(mouse_x >= cx+235 && mouse_x <= cx+300) { if(selected_file != -1) { if(vfs[selected_file].is_dir) { current_dir = selected_file; selected_file = -1; } else { active_notepad_file = selected_file; app_open[5] = true; focused_app = 5; note_idx = vfs[selected_file].len; for(int k=0; k<note_idx; k++) note_buf[k] = vfs[selected_file].content[k]; note_buf[note_idx] = '\0'; } } } else if(mouse_x >= cx+310 && mouse_x <= cx+400) { if(current_dir != -1) { current_dir = vfs[current_dir].parent_id; selected_file = -1; } } ui_needs_redraw = true; click_handled = true; }
                            else if (f == 2) { int sx = win_x[2] + 30; int sy = win_y[2] + 115; int didx = 0; for(int i=0; i<MAX_VFS; i++) { if(vfs[i].in_use && vfs[i].parent_id == current_dir) { int fx = sx + (didx % 5) * 85; int fy = sy + (didx / 5) * 90; if(mouse_x >= fx && mouse_x <= fx+55 && mouse_y >= fy && mouse_y <= fy+55) { selected_file = i; ui_needs_redraw = true; click_handled = true; break; } didx++; } } }
                            else if (f == 8 && game_over) { reset_snake(); ui_needs_redraw = true; click_handled = true; }
                        }
                        if (!click_handled) { for (int i = 8; i >= 1; i--) { if (app_open[i] && i != focused_app) { if (mouse_x >= win_x[i] && mouse_x <= win_x[i] + win_w[i] && mouse_y >= win_y[i] && mouse_y <= win_y[i] + win_h[i]) { focused_app = i; ui_needs_redraw = true; click_handled = true; break; } } } }
                        if (!click_handled && mouse_x >= 20 && mouse_x <= 140) { if (mouse_y >= 30 && mouse_y <= 110) { app_open[1] = true; focused_app = 1; reset_terminal(); ui_needs_redraw = true; } if (mouse_y >= 150 && mouse_y <= 230) { app_open[2] = true; focused_app = 2; ui_needs_redraw = true; } if (mouse_y >= 270 && mouse_y <= 350) { app_open[4] = true; focused_app = 4; ui_needs_redraw = true; } if (mouse_y >= 390 && mouse_y <= 470) { app_open[5] = true; focused_app = 5; active_notepad_file = -1; note_idx = 0; note_buf[0] = '\0'; ui_needs_redraw = true; } }
                        else if (!click_handled && mouse_x >= 140 && mouse_x <= 280) { if (mouse_y >= 30 && mouse_y <= 110) { app_open[6] = true; focused_app = 6; ui_needs_redraw = true; } if (mouse_y >= 150 && mouse_y <= 230) { app_open[7] = true; focused_app = 7; ui_needs_redraw = true; } if (mouse_y >= 270 && mouse_y <= 350) { app_open[8] = true; focused_app = 8; reset_snake(); ui_needs_redraw = true; } }
                    } else if (is_dragging) { win_x[focused_app] = mouse_x - drag_off_x; win_y[focused_app] = mouse_y - drag_off_y; ui_needs_redraw = true; }
                    if (focused_app == 7 && app_open[7]) { int cx = win_x[7] + 20, cy = win_y[7] + 45; if (mouse_x >= cx && mouse_x < cx + 360 && mouse_y >= cy && mouse_y < cy + 260) { int brush_size = (current_paint_color == 0x00F8FAFC) ? 15 : 4; for(int by=0; by<brush_size; by++) for(int bx=0; bx<brush_size; bx++) { int px = mouse_x - cx + bx - (brush_size/2); int py = mouse_y - cy + by - (brush_size/2); if(px>=0 && px<360 && py>=0 && py<260) paint_canvas[py*360 + px] = current_paint_color; } ui_needs_redraw = true; } }
                } else { mouse_was_down = false; is_dragging = false; }
            }
        } else { 
            unsigned char scancode = inb(0x60);
            if (scancode < 58) { 
                char c = scancode_map[scancode];
                if (focused_app == 1) { if (c == '\n') { cmd_buf[cmd_idx] = '\0'; char full_cmd[80]; const char* pfx = "> "; int fi=0, cj=0; while(pfx[fi]) { full_cmd[fi] = pfx[fi]; fi++; } while(cmd_buf[cj]) { full_cmd[fi++] = cmd_buf[cj++]; } full_cmd[fi] = '\0'; term_print(full_cmd); if (cmd_buf[0] == 'c' && cmd_buf[1] == 'l') reset_terminal(); else if (cmd_buf[0] == 'h') term_print("Help: clear, ls, help"); else if (cmd_idx > 0) term_print("Error: Command not found."); cmd_idx = 0; cmd_buf[0] = '\0'; ui_needs_redraw = true; } else if (c == '\b') { if (cmd_idx > 0) { cmd_idx--; cmd_buf[cmd_idx] = '\0'; ui_needs_redraw = true; } } else if (c != 0) { if (cmd_idx < 40) { cmd_buf[cmd_idx++] = c; cmd_buf[cmd_idx] = '\0'; ui_needs_redraw = true; } } }
                else if (focused_app == 5) { if (c == '\b') { if (note_idx > 0) { note_idx--; note_buf[note_idx] = '\0'; ui_needs_redraw = true; } } else if (c != 0) { if (note_idx < 490) { note_buf[note_idx++] = c; note_buf[note_idx] = '\0'; ui_needs_redraw = true; } } if (active_notepad_file != -1) { vfs[active_notepad_file].len = note_idx; for(int k=0; k<note_idx; k++) vfs[active_notepad_file].content[k] = note_buf[k]; vfs[active_notepad_file].content[note_idx] = '\0'; } }
                else if (focused_app == 8 && !game_over) { if (c == 'w' && snake_dir != 2) snake_dir = 0; if (c == 'd' && snake_dir != 3) snake_dir = 1; if (c == 's' && snake_dir != 0) snake_dir = 2; if (c == 'a' && snake_dir != 1) snake_dir = 3; }
            }
        }
    }
}

extern "C" void kernel_main(multiboot_info* mbd) {
    if (mbd->flags & (1 << 12)) { framebuffer = (unsigned int*)(unsigned int)mbd->framebuffer_addr; screen_width = mbd->framebuffer_width; screen_height = mbd->framebuffer_height; screen_pitch = mbd->framebuffer_pitch; }
    for(int i=0; i<MAX_VFS; i++) vfs[i].in_use = false;
    vfs_add(true); vfs_add(false); 
    init_font(); init_system_graphics(); 
    draw_rect(0, 0, screen_width, screen_height, 0x000F172A); 
    draw_string(screen_width/2 - 95, screen_height/2 - 60, "Muhammad OS v2", 0x0010B981); 
    draw_string(screen_width/2 - 80, screen_height/2 - 20, "Booting...", 0x003B82F6);
    for(int i = 0; i <= 300; i+=4) { draw_rect(screen_width/2 - 150, screen_height/2 + 35, i, 12, 0x0010B981); swap_buffers(); sleep(4); }
    init_mouse(); int old_mx = mouse_x, old_my = mouse_y;
    int game_tick = 0;
    while (1) {
        handle_input();
        if (app_open[8] && !game_over) { game_tick++; if (game_tick > 800) { game_tick = 0; for (int i = snake_len - 1; i > 0; i--) { snake_x[i] = snake_x[i-1]; snake_y[i] = snake_y[i-1]; } if (snake_dir == 0) snake_y[0]--; else if (snake_dir == 1) snake_x[0]++; else if (snake_dir == 2) snake_y[0]++; else if (snake_dir == 3) snake_x[0]--;
        if (snake_x[0] < 0 || snake_x[0] >= 38 || snake_y[0] < 0 || snake_y[0] >= 28) game_over = true; for (int i = 1; i < snake_len; i++) if (snake_x[0] == snake_x[i] && snake_y[0] == snake_y[i]) game_over = true;
        if (snake_x[0] == food_x && snake_y[0] == food_y) { if (snake_len < 100) snake_len++; score += 10; food_x = (food_x + 7) % 38; food_y = (food_y + 11) % 28; } ui_needs_redraw = true; } }
        if (ui_needs_redraw) { render_ui(); swap_buffers(); save_mouse_bg(mouse_x, mouse_y); draw_mouse_direct(mouse_x, mouse_y); ui_needs_redraw = false; } 
        else if (mouse_x != old_mx || mouse_y != old_my) { restore_mouse_bg(old_mx, old_my); save_mouse_bg(mouse_x, mouse_y); draw_mouse_direct(mouse_x, mouse_y); old_mx = mouse_x; old_my = mouse_y; }
        sleep(1); 
    }
}