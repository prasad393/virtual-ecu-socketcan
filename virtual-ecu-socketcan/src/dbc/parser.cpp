#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <array>

struct Signal {
    std::string name;
    int start=0, len=0, endian=1, sign=1;
    double scale=1.0, offset=0.0;
};

struct Message {
    std::string name;
    uint32_t id=0;
    int dlc=8;
    std::vector<Signal> signals;
};

struct DBC {
    std::unordered_map<std::string, Message> byName;
};

static int parse_int(const std::string& s) { return std::stoi(s); }
static double parse_double(const std::string& s) { return std::stod(s); }

DBC parse_dbc(const std::string& path) {
    DBC dbc;
    std::ifstream f(path);
    std::string line;
    Message current;
    while (std::getline(f, line)) {
        if (line.rfind("BO_", 0) == 0) {
            std::istringstream iss(line);
            std::string tag; iss >> tag;
            int id; std::string name_colon; int dlc; std::string tx;
            iss >> id >> name_colon >> dlc >> tx;
            std::string name = name_colon.substr(0, name_colon.size()-1);
            current = Message{}; current.name = name; current.id = id; current.dlc = dlc;
            dbc.byName[name] = current;
        } else if (line.rfind(" SG_", 0) == 0 || line.rfind("\t SG_", 0) == 0) {
            std::string s = line;
            auto name_end = s.find(':');
            std::string sig_name = s.substr(5, name_end-5);
            auto pipe = s.find('|', name_end);
            auto at = s.find('@', pipe);
            auto signpos = s.find_first_of("+-", at);
            int start = parse_int(s.substr(name_end+1, pipe-name_end-1));
            int len   = parse_int(s.substr(pipe+1, at-pipe-1));
            int endian = (s[at+1] == '1') ? 1 : 0;
            int sign   = (s[signpos] == '+') ? +1 : -1;
            auto lpar = s.find('(', at);
            auto comma = s.find(',', lpar);
            auto rpar = s.find(')', comma);
            double scale = parse_double(s.substr(lpar+1, comma-lpar-1));
            double offset = parse_double(s.substr(comma+1, rpar-comma-1));
            Signal sig; sig.name=sig_name; sig.start=start; sig.len=len; sig.endian=endian; sig.sign=sign; sig.scale=scale; sig.offset=offset;
            dbc.byName[current.name].signals.push_back(sig);
        }
    }
    return dbc;
}

std::array<uint8_t,8> build_demo_payload(double speed_kmh, double temp_c, const DBC& dbc) {
    auto it = dbc.byName.find("DemoMessage");
    std::array<uint8_t,8> b{}; b.fill(0);
    if (it == dbc.byName.end()) return b;
    auto &msg = it->second;
    for (auto &s : msg.signals) {
        double val = (s.sign > 0) ? speed_kmh : temp_c;
        double rawf = (val - s.offset) / s.scale;
        int32_t v = (int32_t)std::llround(rawf);
        if (s.len==16 && s.endian==1) {
            int byte = s.start / 8;
            b[byte+0] = v & 0xFF;
            b[byte+1] = (v>>8) & 0xFF;
        }
    }
    return b;
}
