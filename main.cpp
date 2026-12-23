#include<iostream>
#include<stdio.h>
#include<typeinfo>
#include<algorithm>
#include<fstream>
#include<cmath>
#include<cstdlib>
#include<sstream>
#include<cstring>
#include<unistd.h>
#include<filesystem>
#include<termios.h>
namespace fs = std::filesystem;

#define HEAD_WHITE		"\e[38;2;253;241;246m"
#define HAIR_BLACK		"\e[38;2;34;34;47m"
#define HAIR_RED		"\e[38;2;119;46;73m"
#define BODY_WHITE		"\e[38;2;253;217;210m"
#define GUM_ORANGE		"\e[38;2;209;133;58m"
#define EYE_RED			"\e[38;2;167;73;91m"
#define ELLEN_PURPLE	"\e[38;2;118;115;160m"
#define COLOR_RESET		"\x1b[0m"
#define BG_WHITE		"\e[48;2;254;254;254m"
#define BG_PURP			"\e[48;2;162;162;216m"
#define BG_DARK			"\e[48;2;118;115;163m"
#define BG_SDARK		"\e[48;2;105;97;121m"
#define BG_RED			"\e[48;2;119;46;73m"

// Getting cpu name
std::string get_cpu_info()
{
	std::ifstream in("/proc/cpuinfo");
	std::string geted;
	while(getline(in, geted)){
		if(geted.find("model name") == std::string::npos)
			continue;
		size_t pos = geted.find(":")+2;
		geted = geted.substr(pos, geted.size()-pos);
		pos = geted.find("@")-1;
		geted = geted.substr(0, pos);
		return geted;
	}
	in.close();
	return "N/F";
}

// Gettign kernel
std::string get_kernel_info()
{
	std::ifstream in("/proc/version");
	std::string geted;
	while(getline(in, geted)){
		if(geted.find("Linux") == std::string::npos)
			continue;
		size_t pos = geted.find("(")-1;
		geted = geted.substr(0, pos);
		return geted;
	}
	in.close();
	return "N/F";
}

// Getting os name
std::string get_os_info()
{
	std::ifstream in("/etc/os-release");
	std::string geted;
	while(getline(in, geted)){
		if(geted.find("PRETTY_NAME") == std::string::npos)
			continue;
		size_t pos = geted.find("\"") + 1;
		geted = geted.substr(pos, geted.size()-pos-1);
		return geted;
	}
	in.close();
	return "N/F";
}

// Getting uptime
std::string get_uptime()
{
	std::string ret = "";
	std::ifstream uptime("/proc/uptime");
	int uptime_sec = 0;
	uptime >> uptime_sec;
	int uptime_min, uptime_hou;
	if(uptime_sec >= 60){
		uptime_min = uptime_sec/60;
		uptime_sec = uptime_sec%60;
		if(uptime_min >= 60){
			uptime_hou = uptime_min/60;
			uptime_min = uptime_min%60;
			ret = std::to_string(uptime_hou) + " hr. " + std::to_string(uptime_min) + " min. " + std::to_string(uptime_sec) + " sec.";
			return ret;
		} else {
			ret = std::to_string(uptime_min) + " min. " + std::to_string(uptime_sec) + " sec.";
			return ret;
		}
	}
	ret = std::to_string(uptime_sec) + " sec.";
	return ret;
}

// Getting ram info
std::string get_mem_info()
{
	std::ifstream in("/proc/meminfo");
	std::string geted;
	float total = 0, used = 0;
	while(getline(in, geted)){
		if(geted.find("MemTotal") != std::string::npos){
			size_t pos = geted.find(":") + 1;
			geted = geted.substr(pos, geted.size()-pos);
			total = (float(atoi(geted.c_str()))/1024.0/1024.0);
		} else if(geted.find("MemAvailable") != std::string::npos) {
			size_t pos = geted.find(":") + 1;
			geted = geted.substr(pos, geted.size()-pos);
			used = (float(atoi(geted.c_str()))/1024.0/1024.0);
		}
	}
	in.close();
	if(total != 0 && used != 0){
		//float used = floor((total - available)*10)/10;
		total = floor(total*10)/10;
		used = total - floor(used*10)/10;
		size_t pos = std::to_string(total).find(".");
		size_t pos2 = std::to_string(used).find(".");
		return std::to_string(used).substr(0,pos2+2) + "Gb / " + std::to_string(total).substr(0,pos+2) + "Gb";
	}
	return "N/F";
}

// Getting gpu info
std::string get_gpu_info()
{
	const fs::path drm = "/sys/class/drm";
	for(auto& e : fs::directory_iterator(drm)){
		std::string name = e.path().filename().string();
		if(name.rfind("card", 0) != 0) continue;
		if(name.find("-") != std::string::npos) continue;

		std::ifstream uevent(e.path()/"device"/"uevent");
		std::string geted;
		std::pair<uint16_t, uint16_t> id;
		uint16_t ven;
		uint16_t dev;
		while(getline(uevent, geted)){
			if(geted.rfind("PCI_ID=", 0) != 0) continue;
			geted = geted.substr(7);
			auto pos = geted.find(":");
			ven = std::stoul(geted.substr(0, pos), nullptr, 16);
			dev = std::stoul(geted.substr(pos+1), nullptr, 16);
			id = std::make_pair(ven, dev);
			break;
		}	
		uevent.close();
		std::ifstream file("/usr/share/hwdata/pci.ids");
		if(!file.is_open()) file.open("/usr/share/misc/pci.ids");
		char vbuf[8], dbuf[8];
		std::snprintf(vbuf, sizeof(vbuf), "%04x", ven);
		std::snprintf(dbuf, sizeof(dbuf), "%04x", dev);
		bool in_ven = false;
		while(getline(file, geted)){
			if(geted.empty() || geted[0] == '#') continue;
			if(geted[0] != '\t'){
				in_ven = (geted.compare(0, 4, vbuf) == 0);
			} else if(in_ven && geted[0] == '\t') {
				if(geted.size() >= 6 && geted.compare(1, 4, dbuf) == 0) {
					size_t s = 6;
					while(s < geted.size() && geted[s] == ' ') ++s;
					geted = geted.substr(s);
					s = geted.find("[") + 1;
					geted = geted.substr(s, geted.size()-s-1);
					return geted;
				}
			}
		}
	}
	return "N/F";
}

// Getting shell info
std::string get_shell_info()
{
	return std::string(getenv("SHELL"));
}

// Getting logname + hostname
std::string get_host_info()
{
	char host[256] = {};
	gethostname(host, sizeof(host));
	return std::string(getenv("LOGNAME")) + "@" + host;
}

// Checking kitty graphics support
bool supports_kitty()
{
	if(!isatty(STDOUT_FILENO) || !isatty(STDIN_FILENO)) return false;
	struct termios oldt, newt;
	if(tcgetattr(STDIN_FILENO, &oldt) != 0) return false;
	newt = oldt;
	newt.c_lflag &= ~(ICANON | ECHO);
	newt.c_cc[VMIN] = 0;
	newt.c_cc[VTIME] = 1;
	tcsetattr(STDIN_FILENO, TCSANOW, &newt);

	const char *query = "\x1b_Gi=31,s=1,v=1,a=q,t=d,f=24;AAAA\x1b\\"
		"\x1b[c";
	write(STDOUT_FILENO, query, strlen(query));

	std::string res;
	char buf[256];
	bool got = false;
	for(int i = 0; i < 20 && !got; ++i) {
		size_t n = read(STDIN_FILENO, buf, sizeof(buf) - 1);
		if(n > 0) {
			buf[n] = '\0';
			res += buf;
			if(res.find("\x1b[?") != std::string::npos) {
				size_t c = res.find('c', res.find("\x1b[?"));
				if(c != std::string::npos) got = true;
			}	
		}
	}
	tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
	return res.find("i=31;OK") != std::string::npos;
}

void write_all(int fd, const char* data, size_t len) {
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(fd, data + off, len - off);
        if (n <= 0) break;
        off += n;
    }
}

void draw_kitty()
{
	system("clear");
	system("kitty +kitten icat --align left /usr/share/ellenfetch/ellen_small.png");
	write_all(STDOUT_FILENO, "\033[1;33H", 8);
	std::cout << ELLEN_PURPLE << "    Host      - " << COLOR_RESET << get_host_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    OS        - " << COLOR_RESET << get_os_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    Kernel    - " << COLOR_RESET << get_kernel_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    Shell     - " << COLOR_RESET << get_shell_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    CPU       - " << COLOR_RESET << get_cpu_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    GPU       - " << COLOR_RESET << get_gpu_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    Memory    - " << COLOR_RESET << get_mem_info() << '\n';
    std::cout << ELLEN_PURPLE << "                                    Uptime    - " << COLOR_RESET << get_uptime() << '\n';
    std::cout << "\n\n\n\n\n\n\n\n";
}

int main()
{
	if(!isatty(STDOUT_FILENO)) return 0;
	if(supports_kitty()){
		draw_kitty();
	} else {
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⠿⠿⠿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⠛⠉⢉⣉⠉⠛⠋⣉⣠⣤⣤⣤⣄⡉⠙⠿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    Host      - " << COLOR_RESET << get_host_info() << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⣿⠿⠟⠛⠉" << HEAD_WHITE << "⢠⣶⣿⣿⣿⣿⠀⡀⣿⣿⣿⣿⣿⣿⣿⣷⠀⠀" << COLOR_RESET << "⣈⣉⡉⠙⠛⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    OS        - " << COLOR_RESET << get_os_info() << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⠟⠁" << HEAD_WHITE << "⣠⣶⠖⡀⡘⣿⣿⣿⣿⣿⠀⡇⢿⣿⣿⣿⡟⠉⢿⠏⡔⣰⣿⣿⣿⣿⣦⡀" << COLOR_RESET << "⠻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    Kernel    - " << COLOR_RESET << get_kernel_info() << '\n';
		std::cout << "⣿⣿⣿⣿⣿⡟" << HEAD_WHITE << "⢀⣾⣿⠟⣀⢰⢰⡘⣿⣿⣿⣿⠀⣷⠸⣿⣿⣿⡇⣶⡄⢸⠃⣿⣿⣿⣿⣿⣿⣿⡄" << COLOR_RESET << "⠸⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    Shell     - " << COLOR_RESET << get_shell_info() << '\n';
		std::cout << "⣿⣿⣿⣿⣿⠇" << HEAD_WHITE << "⠀⠹⢋⣴⡏⢸⡆⠓⠈⠉⠁⠀⡀⠀⠀⠀⠀⠀⠀⣿⣿⡄⠸⢿⡟⡀⣿⣿⣿⠟⣁⠀" << COLOR_RESET << "⢿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    CPU       - " << COLOR_RESET << get_cpu_info() << '\n';
		std::cout << "⣿⣿⣿⣿⡏" << HEAD_WHITE << "⢀⡆⠀⣼⣿⡿⠄⠀⠀⠀⠰⡾⠟⠋⠁⠀⠀⠀⠢⠈⠙⣿⡇⠈⠲⠀⣗⠘⢟⣥⡾⢃⠀" << COLOR_RESET << "⢀⣿⣿⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    GPU       - " << COLOR_RESET << get_gpu_info() << '\n';
		std::cout << "⣿⣿⣿⣿" << HEAD_WHITE << "⠀⢸⣷⠄⢹⡏⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢸⠃⠈⠄⠒⣿⢠⣌⠻⢡⣿⣧⡈" << COLOR_RESET << "⠛⠻⣿⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    Memory    - " << COLOR_RESET << get_mem_info() << '\n';
		std::cout << "⣿⣿⣿⣿⣇" << HEAD_WHITE << "⠘⡃⠀⠀⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠃⢀⠙⣧⡙⠿⠿⠧⢀⠀" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << ELLEN_PURPLE << "    Uptime    - " << COLOR_RESET << get_uptime() << '\n';
		std::cout << "⣿⣿⣿⣿⠏" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠳⠈⢷⡐⣶⣿⣿⠀" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⣿⠋" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀" << BODY_WHITE << "⣠" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢠⡈⡇⠈⢁⢀⡄" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⡏" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀" << BODY_WHITE << "⣴⣿⡄" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠁⣿⠀⠈⣿⡅" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⠁⠀⠀⠀⠀⠀" << BODY_WHITE << "⢠⣾⣿⣿⣷⡀" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⡟⠀⠀⢱⡃" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿" << BODY_WHITE << "⠀⠀⠀⠀⠀⣬⣭⣛⡛⠿⠿⣷⡄⠀⣄⠀⠀⠀⠀⠀⠀⠀⠀⠀⢠⠀⠀⠀⠀⠀⠀⠀⠀⠀" << HEAD_WHITE << "⠃⠀⠀⢸⡇" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿" << HAIR_RED << "⠀⠀⢸⡄⠀" << BODY_WHITE <<"⠸⢿⣟⡛⠿⢶⣶⣾⣷⣼⣿⠀⠀⠀⠀⠀⠀⠀⣰⡇⠀⠀⠀⠀" << COLOR_RESET << "⠆⠲⠖⠶⠆⠀⠀⠀" << HEAD_WHITE << "⢸⡅" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⡆" << HAIR_RED << "⠀⢠⡄⠀⠀⠀⠀" << BODY_WHITE << "⠉⠻⢶⣽⣿⣿⣿⣿⣣⣭⣽⠽⠟⠛⠛⠟⠀⠀⠀⠀" << COLOR_RESET << "⣄⣤⣄⣤⣄⠄" << HEAD_WHITE << "⠀⠀⠀⡼⡇" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⡿⠇" << HAIR_RED << "⠀⠘⠇" << BODY_WHITE << "⢸⣇" << EYE_RED << "⢹⣷⣶⡄" << BODY_WHITE << "⢀⣻⣿⣿⣿⡿⠉⠉" << EYE_RED << "⣀⣀⣀⣀⣀⡀" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣿⡇" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" <<'\n';
		std::cout << HAIR_RED "⠁⠠⠲⡆⠀⠞" << BODY_WHITE << "⣨⣿" << EYE_RED << "⠸⠿⠿⠇" << BODY_WHITE << "⣸⣿⣿⣿⣿⣿⣿⡇" << EYE_RED << "⣿⣿⣿⣿⣿⠃⠆" << HAIR_RED << "⠀⠀⠀⠀⠀⠀⠀⠀⣷⠀⠀" << HEAD_WHITE << "⢸⣿⡇" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⠗" << HAIR_RED << "⠀⣠⣾⡇" << BODY_WHITE << "⢾⣿⣿⡶" << GUM_ORANGE << "⣪⣭⣤⣭⣝" << BODY_WHITE << "⢿⣿⣿⣿⣿⣷⣶⣦" << EYE_RED << "⣭⠭⡛" << COLOR_RESET << "⠀⠀⠀⠀⢈⠐⠠⠀⠀" << HAIR_RED << "⣰⣿⠀⠀" << HEAD_WHITE << "⠈⠿⠇" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n'; 
		std::cout << "⣄" << HAIR_RED << "⡈⠙⠋⣳⡈" << BODY_WHITE << "⢿⡟" << GUM_ORANGE << "⣴⣿⣿⣿⣿⣿⣆" << BODY_WHITE << "⢻⣿⣿⣿⣿⣿⣿⣿⣿⣷⣿⣿⠃" << HAIR_RED << "⠀⠀⠀⠀⠀⢠⠟⢁⠀⠀⠀⠀⠀" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⡀" << HAIR_RED << "⠀⢋⣁" << COLOR_RESET << "⣀" << BODY_WHITE << "⠁" << GUM_ORANGE << "⡻⢿⣿⣿⣿⣿⠏" << BODY_WHITE << "⣼⣿⣿⣿⣿⣿⣿⣿⣿⣿⡿⠟⠀⠀⠀⠀" << HAIR_RED << "⠀⢠⣶⡞⠿⠷⠄⠀⠀⠀" << COLOR_RESET << "⢸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⡇" << GUM_ORANGE << "⡈⠳⢶⣭⠍⠁" << BODY_WHITE << "⠚⠛⠛⠛⠟⠛⠛⠛⠋⡉" << HEAD_WHITE << "⢠⠖⠁⢾⠀⠀⢀⣠⣄⣀⣀⣶⣶⠀⢀⠀⠀" << COLOR_RESET << "⠸⣿⣿⣿⣿⣿⣿" << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⡇" << BODY_WHITE << "⢻⠲⣦⣤⣶⣾⣷⣦⠈⠋⠀⠂⠂⠀⠀⠁⠃⠀⠀⠀" << HEAD_WHITE << "⣰⣟⣿⣿⣿⣾⡿⠟⢻⡄⠘⢳⣀⠀⠀⠀" << COLOR_RESET << "⠈⡈⠀⢹    " << BG_WHITE << "     " << BG_PURP << "     " << BG_DARK << "     " << BG_SDARK << "     " << BG_RED << "     " << COLOR_RESET << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⡇" << BODY_WHITE << "⢸⡠⣿⣿⣿⣿⣿⣧" << HEAD_WHITE << "⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢻⣷⠿⠛⠋⠁⣠⡆⠈⠓⠀⠀⠛⠿⠆⠌⠁" << COLOR_RESET << "⠀⣠⣾    " << BG_WHITE << "     " << BG_PURP << "     " << BG_DARK << "     " << BG_SDARK << "     " << BG_RED << "     " << COLOR_RESET << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⡇" << BODY_WHITE << "⠈⠛⠛⠛⠛⠛⠛⠛" << COLOR_RESET << "⠀⣤⣤⡀⢀⣀⡤⢠⣤⡀⢠⡀" << HEAD_WHITE << "⠋⠀⠴⠚⠛⠛⠛⠛⠛⠒" << COLOR_RESET << "⣀⠀⠀⢠⣤⣤⣶⣾⣿⣿" << '\n';
		std::cout << "⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣶⣿⣷⣷⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿" << '\n';
	}
	return 0;
}
