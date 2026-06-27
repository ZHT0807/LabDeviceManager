#include <clocale>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// 控制台核心版使用 txt 文件保存数据，后续 EasyX 阶段继续复用这些文件。
const string USERS_FILE = "users.txt";
const string DEVICES_FILE = "devices.txt";
const string RESERVATIONS_FILE = "reservations.txt";
const string USAGE_FILE = "usage.txt";
const string REPAIRS_FILE = "repairs.txt";
const string MATERIALS_FILE = "materials.txt";
const string STATISTICS_FILE = "statistics.csv";
const string LOGS_FILE = "logs.txt";
const string BACKUP_FOLDER = "backup";

struct User {
    string username; // 用户名
    string password; // 密码
    string role;     // 角色：管理员、教师、学生
    string status;   // 状态：正常、禁用
    string phone;    // 联系电话
};

struct Device {
    string id;           // 设备编号
    string name;         // 设备名称
    string model;        // 设备型号
    string type;         // 设备类型
    string status;       // 设备状态
    string location;     // 所在位置
    string rule;         // 使用规则
    string purchaseDate; // 购入日期
};

struct Reservation {
    string id;        // 预约编号
    string deviceId;  // 设备编号
    string username;  // 预约人
    string startTime; // 开始时间
    string endTime;   // 结束时间
    string purpose;   // 预约用途
    string phone;     // 联系电话
    string status;    // 预约状态
};

struct UsageRecord {
    string id;            // 使用记录编号
    string reservationId; // 对应预约编号
    string deviceId;      // 设备编号
    string deviceName;    // 设备名称
    string username;      // 使用人
    string actualStart;   // 实际开始时间
    string actualEnd;     // 实际结束时间
    string confirmer;     // 确认人
    string description;   // 使用说明
};

struct Repair {
    string id;          // 报修编号
    string deviceId;    // 设备编号
    string deviceName;  // 设备名称
    string reporter;    // 报修人
    string reason;      // 故障原因
    string level;       // 故障等级：一般、较重、严重
    string phone;       // 联系电话
    string reportTime;  // 报修时间
    string status;      // 处理状态：未处理、已处理
    string result;      // 处理结果
};

struct Material {
    string id;     // 耗材编号
    string name;   // 耗材名称
    int stock;     // 当前库存
    int threshold; // 报警阈值
    string note;   // 备注
};

struct DeviceStatistic {
    string deviceId;     // 设备编号
    string deviceName;   // 设备名称
    string deviceType;   // 设备类型
    string deviceStatus; // 设备状态
    int reservationCount; // 最近 7 天预约次数
    double usageHours;    // 最近 7 天使用小时
    double usageRate;     // 最近 7 天使用率
};

struct LogRecord {
    string time;     // 操作时间
    string username; // 用户名
    string role;     // 用户角色
    string type;     // 操作类型
    string content;  // 操作内容
};

struct DateTime {
    int year;
    int month;
    int day;
    int hour;
    int minute;
};

string trim(const string& text) {
    size_t left = 0;
    while (left < text.size() && (text[left] == ' ' || text[left] == '\t' || text[left] == '\r' || text[left] == '\n')) {
        left++;
    }

    size_t right = text.size();
    while (right > left && (text[right - 1] == ' ' || text[right - 1] == '\t' || text[right - 1] == '\r' || text[right - 1] == '\n')) {
        right--;
    }

    return text.substr(left, right - left);
}

bool fileExists(const string& fileName) {
    ifstream fin(fileName.c_str());
    return fin.good();
}

bool createDirectoryIfNeeded(const string& folderName) {
#ifdef _WIN32
    DWORD attributes = GetFileAttributesA(folderName.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return true;
    }

    if (CreateDirectoryA(folderName.c_str(), NULL)) {
        return true;
    }

    return GetLastError() == ERROR_ALREADY_EXISTS;
#else
    return false;
#endif
}

bool copyFileBinary(const string& sourceFile, const string& targetFile) {
    ifstream fin(sourceFile.c_str(), ios::binary);
    if (!fin.is_open()) {
        return false;
    }

    ofstream fout(targetFile.c_str(), ios::binary);
    if (!fout.is_open()) {
        return false;
    }

    char buffer[4096];
    while (fin.read(buffer, sizeof(buffer))) {
        fout.write(buffer, sizeof(buffer));
        if (fout.fail()) {
            return false;
        }
    }

    streamsize restCount = fin.gcount();
    if (restCount > 0) {
        fout.write(buffer, restCount);
    }

    return !fin.bad() && !fout.fail();
}

void removeUtf8Bom(string& line) {
    if (line.size() >= 3 &&
        (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF) {
        line = line.substr(3);
    }
}

vector<string> split(const string& line, char separator) {
    vector<string> parts;
    string item;
    stringstream ss(line);
    while (getline(ss, item, separator)) {
        parts.push_back(item);
    }
    return parts;
}

bool containsSeparator(const string& text) {
    return text.find('|') != string::npos;
}

bool isDigitChar(char ch) {
    return ch >= '0' && ch <= '9';
}

int stringToInt(const string& text) {
    int value = 0;
    for (size_t i = 0; i < text.size(); i++) {
        value = value * 10 + (text[i] - '0');
    }
    return value;
}

bool isLeapYear(int year) {
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

int getDaysInMonth(int year, int month) {
    int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

bool parseDateTime(const string& text, DateTime& dt) {
    // 格式必须严格为：YYYY-MM-DD HH:MM，例如 2026-06-16 09:00。
    if (text.size() != 16) {
        return false;
    }

    if (text[4] != '-' || text[7] != '-' || text[10] != ' ' || text[13] != ':') {
        return false;
    }

    int digitPositions[] = { 0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15 };
    for (int i = 0; i < 12; i++) {
        if (!isDigitChar(text[digitPositions[i]])) {
            return false;
        }
    }

    dt.year = stringToInt(text.substr(0, 4));
    dt.month = stringToInt(text.substr(5, 2));
    dt.day = stringToInt(text.substr(8, 2));
    dt.hour = stringToInt(text.substr(11, 2));
    dt.minute = stringToInt(text.substr(14, 2));

    if (dt.month < 1 || dt.month > 12) {
        return false;
    }
    if (dt.day < 1 || dt.day > getDaysInMonth(dt.year, dt.month)) {
        return false;
    }
    if (dt.hour < 0 || dt.hour > 23) {
        return false;
    }
    if (dt.minute < 0 || dt.minute > 59) {
        return false;
    }

    return true;
}

time_t toTimeT(const DateTime& dt) {
    tm timeInfo = {};
    timeInfo.tm_year = dt.year - 1900;
    timeInfo.tm_mon = dt.month - 1;
    timeInfo.tm_mday = dt.day;
    timeInfo.tm_hour = dt.hour;
    timeInfo.tm_min = dt.minute;
    timeInfo.tm_sec = 0;
    timeInfo.tm_isdst = -1;
    return mktime(&timeInfo);
}

bool textToTimeT(const string& text, time_t& result) {
    DateTime dt;
    if (!parseDateTime(text, dt)) {
        return false;
    }
    result = toTimeT(dt);
    return true;
}

bool isTimeInRecent7Days(time_t value, time_t nowTime) {
    const int secondsPerDay = 24 * 60 * 60;
    time_t startTime = nowTime - 7 * secondsPerDay;
    return value >= startTime && value <= nowTime;
}

bool isSameDay(const DateTime& a, const DateTime& b) {
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

bool isValidPhone(const string& phone) {
    if (phone.size() != 11 || phone[0] != '1') {
        return false;
    }

    for (size_t i = 0; i < phone.size(); i++) {
        if (!isDigitChar(phone[i])) {
            return false;
        }
    }

    return true;
}

bool isValidPassword(const string& password) {
    if (password.size() < 6) {
        return false;
    }
    if (containsSeparator(password)) {
        return false;
    }

    bool hasNonSpace = false;
    for (size_t i = 0; i < password.size(); i++) {
        if (password[i] != ' ') {
            hasNonSpace = true;
            break;
        }
    }
    return hasNonSpace;
}

bool isValidUsername(const string& username) {
    return !username.empty() && !containsSeparator(username) && username.find(' ') == string::npos;
}

void setupConsoleEncoding() {
    // MSVC 使用 /utf-8 编译时，中文字符串按 UTF-8 输出。
    // Windows 控制台默认可能是 GBK/936，这里改成 UTF-8，避免中文显示成乱码。
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    setlocale(LC_ALL, ".UTF-8");
}

string fourDigitNumber(int number) {
    stringstream ss;
    ss << setw(4) << setfill('0') << number;
    return ss.str();
}

tm getLocalDateByOffset(int dayOffset) {
    chrono::system_clock::time_point now = chrono::system_clock::now();
    chrono::system_clock::time_point target = now + chrono::hours(24 * dayOffset);
    time_t rawTime = chrono::system_clock::to_time_t(target);
    tm localTime = *localtime(&rawTime);
    return localTime;
}

string currentDateCompact() {
    tm localTime = getLocalDateByOffset(0);
    stringstream ss;
    ss << setw(4) << setfill('0') << localTime.tm_year + 1900
       << setw(2) << setfill('0') << localTime.tm_mon + 1
       << setw(2) << setfill('0') << localTime.tm_mday;
    return ss.str();
}

string currentDateTimeText() {
    tm localTime = getLocalDateByOffset(0);
    stringstream ss;
    ss << setw(4) << setfill('0') << localTime.tm_year + 1900 << "-"
       << setw(2) << setfill('0') << localTime.tm_mon + 1 << "-"
       << setw(2) << setfill('0') << localTime.tm_mday << " "
       << setw(2) << setfill('0') << localTime.tm_hour << ":"
       << setw(2) << setfill('0') << localTime.tm_min;
    return ss.str();
}

string currentBackupTimestamp() {
    tm localTime = getLocalDateByOffset(0);
    stringstream ss;
    ss << setw(4) << setfill('0') << localTime.tm_year + 1900
       << setw(2) << setfill('0') << localTime.tm_mon + 1
       << setw(2) << setfill('0') << localTime.tm_mday << "_"
       << setw(2) << setfill('0') << localTime.tm_hour
       << setw(2) << setfill('0') << localTime.tm_min
       << setw(2) << setfill('0') << localTime.tm_sec;
    return ss.str();
}

string formatDateTimeByOffset(int dayOffset, int hour, int minute) {
    tm localTime = getLocalDateByOffset(dayOffset);
    stringstream ss;
    ss << setw(4) << setfill('0') << localTime.tm_year + 1900 << "-"
       << setw(2) << setfill('0') << localTime.tm_mon + 1 << "-"
       << setw(2) << setfill('0') << localTime.tm_mday << " "
       << setw(2) << setfill('0') << hour << ":"
       << setw(2) << setfill('0') << minute;
    return ss.str();
}

User* findUser(vector<User>& users, const string& username) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].username == username) {
            return &users[i];
        }
    }
    return NULL;
}

Device* findDevice(vector<Device>& devices, const string& deviceId) {
    for (size_t i = 0; i < devices.size(); i++) {
        if (devices[i].id == deviceId) {
            return &devices[i];
        }
    }
    return NULL;
}

Reservation* findReservation(vector<Reservation>& reservations, const string& reservationId) {
    for (size_t i = 0; i < reservations.size(); i++) {
        if (reservations[i].id == reservationId) {
            return &reservations[i];
        }
    }
    return NULL;
}

Repair* findRepair(vector<Repair>& repairs, const string& repairId) {
    for (size_t i = 0; i < repairs.size(); i++) {
        if (repairs[i].id == repairId) {
            return &repairs[i];
        }
    }
    return NULL;
}

Material* findMaterial(vector<Material>& materials, const string& materialId) {
    for (size_t i = 0; i < materials.size(); i++) {
        if (materials[i].id == materialId) {
            return &materials[i];
        }
    }
    return NULL;
}

string getUserRole(const vector<User>& users, const string& username) {
    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].username == username) {
            return users[i].role;
        }
    }
    return "";
}

bool isAdmin(const User& user) {
    return user.role == "管理员";
}

bool isTeacher(const User& user) {
    return user.role == "教师";
}

bool isStudent(const User& user) {
    return user.role == "学生";
}

string chooseUserRoleForManage() {
    cout << "请选择用户角色：1. 教师  2. 学生：";
    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "1") {
        return "教师";
    }
    if (choice == "2") {
        return "学生";
    }
    return "";
}

string normalizeDeviceId(string deviceId) {
    deviceId = trim(deviceId);
    if (!deviceId.empty() && deviceId[0] == 'd') {
        deviceId[0] = 'D';
    }
    return deviceId;
}

string normalizeMaterialId(string materialId) {
    materialId = trim(materialId);
    if (!materialId.empty() && materialId[0] == 'm') {
        materialId[0] = 'M';
    }
    return materialId;
}

bool isNonNegativeIntegerText(const string& text) {
    if (text.empty()) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        if (!isDigitChar(text[i])) {
            return false;
        }
    }
    return true;
}

bool readNonNegativeInt(const string& prompt, int& value) {
    string input;
    cout << prompt;
    getline(cin, input);
    input = trim(input);

    if (!isNonNegativeIntegerText(input)) {
        cout << "输入失败：必须输入非负整数。" << endl;
        return false;
    }

    value = stringToInt(input);
    return true;
}

bool isValidDeviceStatus(const string& status) {
    return status == "空闲" || status == "已预约" || status == "使用中" || status == "维护中" || status == "故障";
}

bool isValidRepairLevel(const string& level) {
    return level == "一般" || level == "较重" || level == "严重";
}

string chooseRepairLevel() {
    cout << "请选择故障等级：1. 一般  2. 较重  3. 严重：";
    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "1") {
        return "一般";
    }
    if (choice == "2") {
        return "较重";
    }
    if (choice == "3") {
        return "严重";
    }
    return "";
}

string chooseRepairDeviceStatusAfterProcess() {
    cout << "请选择处理后设备状态：1. 空闲  2. 维护中：";
    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "1") {
        return "空闲";
    }
    if (choice == "2") {
        return "维护中";
    }
    return "";
}

bool isValidPurchaseDate(const string& dateText) {
    if (dateText.size() != 10) {
        return false;
    }
    if (dateText[4] != '-' || dateText[7] != '-') {
        return false;
    }

    int digitPositions[] = { 0, 1, 2, 3, 5, 6, 8, 9 };
    for (int i = 0; i < 8; i++) {
        if (!isDigitChar(dateText[digitPositions[i]])) {
            return false;
        }
    }

    int year = stringToInt(dateText.substr(0, 4));
    int month = stringToInt(dateText.substr(5, 2));
    int day = stringToInt(dateText.substr(8, 2));

    if (month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > getDaysInMonth(year, month)) {
        return false;
    }
    return true;
}

bool inputRequiredText(const string& prompt, string& value) {
    cout << prompt;
    getline(cin, value);
    value = trim(value);

    if (value.empty()) {
        cout << "输入不能为空。" << endl;
        return false;
    }
    if (containsSeparator(value)) {
        cout << "输入内容不能包含 | 符号。" << endl;
        return false;
    }
    return true;
}

string chooseDeviceStatus(bool teacherOnly) {
    if (teacherOnly) {
        cout << "请选择设备状态：1. 使用中  2. 故障：";
        string choice;
        getline(cin, choice);
        choice = trim(choice);
        if (choice == "1") {
            return "使用中";
        }
        if (choice == "2") {
            return "故障";
        }
        return "";
    }

    cout << "请选择设备状态：1. 空闲  2. 已预约  3. 使用中  4. 维护中  5. 故障：";
    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "1") {
        return "空闲";
    }
    if (choice == "2") {
        return "已预约";
    }
    if (choice == "3") {
        return "使用中";
    }
    if (choice == "4") {
        return "维护中";
    }
    if (choice == "5") {
        return "故障";
    }
    return "";
}

string makeDeviceId(const vector<Device>& devices) {
    int maxNumber = 0;

    for (size_t i = 0; i < devices.size(); i++) {
        const string& id = devices[i].id;
        if (id.size() >= 2 && id[0] == 'D') {
            string numberPart = id.substr(1);
            bool allDigits = true;
            for (size_t j = 0; j < numberPart.size(); j++) {
                if (!isDigitChar(numberPart[j])) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int number = stringToInt(numberPart);
                if (number > maxNumber) {
                    maxNumber = number;
                }
            }
        }
    }

    stringstream ss;
    ss << "D" << setw(3) << setfill('0') << maxNumber + 1;
    return ss.str();
}

bool deviceHasReservation(const vector<Reservation>& reservations, const string& deviceId) {
    for (size_t i = 0; i < reservations.size(); i++) {
        if (reservations[i].deviceId == deviceId) {
            return true;
        }
    }
    return false;
}

vector<User> createDefaultUsers() {
    vector<User> users;
    users.push_back({ "admin", "123456", "管理员", "正常", "13800138000" });
    users.push_back({ "teacher", "123456", "教师", "正常", "13800138001" });
    users.push_back({ "student", "123456", "学生", "正常", "13800138002" });
    return users;
}

vector<Device> createDefaultDevices() {
    vector<Device> devices;
    devices.push_back({ "D001", "机械臂", "UR5", "机器人设备", "空闲", "机器人实验室A区", "预约后按规程使用", "2023-03-12" });
    devices.push_back({ "D002", "机械臂", "AUBO-i5", "机器人设备", "空闲", "机器人实验室A区", "预约后按规程使用", "2023-04-18" });
    devices.push_back({ "D003", "四足机器人", "CyberDog", "机器人设备", "已预约", "机器人实验室B区", "需教师在场指导", "2024-01-10" });
    devices.push_back({ "D004", "无人车", "AGV-01", "移动平台", "空闲", "智能车实验区", "室内测试使用", "2022-10-05" });
    devices.push_back({ "D005", "无人车", "AGV-02", "移动平台", "空闲", "智能车实验区", "室内测试使用", "2022-11-08" });
    devices.push_back({ "D006", "激光雷达", "RPLIDAR-A2", "传感器", "空闲", "传感器柜1号", "轻拿轻放", "2023-07-21" });
    devices.push_back({ "D007", "深度相机", "Intel RealSense D435", "视觉设备", "故障", "视觉实验室", "连接前检查线缆", "2023-09-14" });
    devices.push_back({ "D008", "深度相机", "Intel RealSense D455", "视觉设备", "空闲", "视觉实验室", "连接前检查线缆", "2023-09-20" });
    devices.push_back({ "D009", "开发板", "Jetson Nano", "开发平台", "空闲", "嵌入式实验室", "注意静电防护", "2022-05-30" });
    devices.push_back({ "D010", "开发板", "Raspberry Pi 4B", "开发平台", "空闲", "嵌入式实验室", "注意静电防护", "2022-06-15" });
    devices.push_back({ "D011", "服务器", "AI-Server-01", "计算设备", "维护中", "服务器机房", "远程登录需登记", "2021-12-01" });
    devices.push_back({ "D012", "传感器套件", "SensorKit-V2", "传感器", "空闲", "传感器柜2号", "使用后归还完整套件", "2024-02-26" });
    return devices;
}

vector<Reservation> createDefaultReservations() {
    vector<Reservation> reservations;
    vector<string> deviceIds = { "D003", "D009", "D010", "D001", "D008", "D002", "D004", "D005", "D006", "D012" };
    vector<string> users = { "student", "teacher", "student", "admin", "student" };
    vector<string> purposes = { "课程实验", "算法测试", "毕业设计", "设备演示", "课堂教学" };
    vector<int> hours = { 9, 10, 14, 15, 16 };
    string datePart = currentDateCompact();

    for (int i = 0; i < 50; i++) {
        string status;
        int dayOffset;

        if (i < 10) {
            status = "待审核";
            dayOffset = 1 + (i % 5);
        } else if (i < 25) {
            status = "已通过";
            dayOffset = 1 + (i % 7);
        } else if (i < 40) {
            status = "已完成";
            dayOffset = -1 - (i % 7);
        } else if (i < 45) {
            status = "已拒绝";
            dayOffset = (i % 2 == 0) ? 2 + (i % 5) : -1 - (i % 5);
        } else {
            status = "已取消";
            dayOffset = (i % 2 == 0) ? 3 + (i % 4) : -2 - (i % 4);
        }

        int startHour = hours[i % hours.size()];
        int endHour = startHour + 1 + (i % 2);

        Reservation r;
        r.id = "YY" + datePart + fourDigitNumber(i + 1);
        r.deviceId = deviceIds[i % deviceIds.size()];
        r.username = users[i % users.size()];
        r.startTime = formatDateTimeByOffset(dayOffset, startHour, 0);
        r.endTime = formatDateTimeByOffset(dayOffset, endHour, 0);
        r.purpose = purposes[i % purposes.size()];
        r.phone = "1380013800" + string(1, char('0' + (i % 10)));
        r.status = status;
        reservations.push_back(r);
    }

    return reservations;
}

vector<Repair> createDefaultRepairs() {
    vector<Repair> repairs;
    string datePart = currentDateCompact();

    repairs.push_back({ "BX" + datePart + "0001", "D007", "深度相机", "student", "图像采集异常", "严重", "13800138002", formatDateTimeByOffset(-1, 10, 30), "未处理", "未处理" });
    repairs.push_back({ "BX" + datePart + "0002", "D011", "服务器", "teacher", "远程连接不稳定", "较重", "13800138001", formatDateTimeByOffset(-2, 15, 20), "已处理", "已安排维护检查" });
    repairs.push_back({ "BX" + datePart + "0003", "D006", "激光雷达", "student", "扫描数据偶尔丢失", "一般", "13800138002", formatDateTimeByOffset(-3, 9, 10), "未处理", "未处理" });

    return repairs;
}

vector<Material> createDefaultMaterials() {
    vector<Material> materials;
    materials.push_back({ "M001", "杜邦线", 120, 30, "常用连接线" });
    materials.push_back({ "M002", "舵机", 12, 5, "机器人实验备用" });
    materials.push_back({ "M003", "锂电池", 6, 8, "低于阈值需采购" });
    materials.push_back({ "M004", "螺丝包", 80, 20, "M3/M4 混合规格" });
    materials.push_back({ "M005", "传感器模块", 10, 10, "库存不足时优先补充" });
    return materials;
}

vector<LogRecord> createDefaultLogs() {
    vector<LogRecord> logs;
    logs.push_back({ formatDateTimeByOffset(-2, 9, 0), "admin", "管理员", "登录系统", "管理员登录系统" });
    logs.push_back({ formatDateTimeByOffset(-2, 9, 15), "admin", "管理员", "修改设备状态", "设备 D007 状态设为故障" });
    logs.push_back({ formatDateTimeByOffset(-1, 10, 30), "student", "学生", "提交报修", "报修设备 D007，等级：严重" });
    logs.push_back({ formatDateTimeByOffset(-1, 15, 20), "teacher", "教师", "查看统计报表", "查看最近 7 天统计报表" });
    return logs;
}

bool saveUsers(const vector<User>& users) {
    ofstream fout(USERS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < users.size(); i++) {
        fout << users[i].username << "|"
             << users[i].password << "|"
             << users[i].role << "|"
             << users[i].status << "|"
             << users[i].phone << endl;
    }

    return true;
}

bool saveDevices(const vector<Device>& devices) {
    ofstream fout(DEVICES_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < devices.size(); i++) {
        fout << devices[i].id << "|"
             << devices[i].name << "|"
             << devices[i].model << "|"
             << devices[i].type << "|"
             << devices[i].status << "|"
             << devices[i].location << "|"
             << devices[i].rule << "|"
             << devices[i].purchaseDate << endl;
    }

    return true;
}

bool saveReservations(const vector<Reservation>& reservations) {
    ofstream fout(RESERVATIONS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < reservations.size(); i++) {
        fout << reservations[i].id << "|"
             << reservations[i].deviceId << "|"
             << reservations[i].username << "|"
             << reservations[i].startTime << "|"
             << reservations[i].endTime << "|"
             << reservations[i].purpose << "|"
             << reservations[i].phone << "|"
             << reservations[i].status << endl;
    }

    return true;
}

bool saveUsageRecords(const vector<UsageRecord>& usageRecords) {
    ofstream fout(USAGE_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < usageRecords.size(); i++) {
        fout << usageRecords[i].id << "|"
             << usageRecords[i].reservationId << "|"
             << usageRecords[i].deviceId << "|"
             << usageRecords[i].deviceName << "|"
             << usageRecords[i].username << "|"
             << usageRecords[i].actualStart << "|"
             << usageRecords[i].actualEnd << "|"
             << usageRecords[i].confirmer << "|"
             << usageRecords[i].description << endl;
    }

    return true;
}

bool saveRepairs(const vector<Repair>& repairs) {
    ofstream fout(REPAIRS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < repairs.size(); i++) {
        fout << repairs[i].id << "|"
             << repairs[i].deviceId << "|"
             << repairs[i].deviceName << "|"
             << repairs[i].reporter << "|"
             << repairs[i].reason << "|"
             << repairs[i].level << "|"
             << repairs[i].phone << "|"
             << repairs[i].reportTime << "|"
             << repairs[i].status << "|"
             << repairs[i].result << endl;
    }

    return true;
}

bool saveMaterials(const vector<Material>& materials) {
    ofstream fout(MATERIALS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < materials.size(); i++) {
        fout << materials[i].id << "|"
             << materials[i].name << "|"
             << materials[i].stock << "|"
             << materials[i].threshold << "|"
             << materials[i].note << endl;
    }

    return true;
}

bool saveLogs(const vector<LogRecord>& logs) {
    ofstream fout(LOGS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    for (size_t i = 0; i < logs.size(); i++) {
        fout << logs[i].time << "|"
             << logs[i].username << "|"
             << logs[i].role << "|"
             << logs[i].type << "|"
             << logs[i].content << endl;
    }

    return true;
}

bool writeLog(const User& currentUser, const string& type, const string& content) {
    ofstream fout(LOGS_FILE.c_str(), ios::app);
    if (!fout.is_open()) {
        return false;
    }

    fout << currentDateTimeText() << "|"
         << currentUser.username << "|"
         << currentUser.role << "|"
         << type << "|"
         << content << endl;
    return true;
}

vector<User> loadUsers() {
    vector<User> users;

    if (!fileExists(USERS_FILE)) {
        users = createDefaultUsers();
        saveUsers(users);
        return users;
    }

    ifstream fin(USERS_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 5) {
            users.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4] });
        }
    }

    if (users.empty()) {
        users = createDefaultUsers();
        saveUsers(users);
    }

    return users;
}

vector<Device> loadDevices() {
    vector<Device> devices;

    if (!fileExists(DEVICES_FILE)) {
        devices = createDefaultDevices();
        saveDevices(devices);
        return devices;
    }

    ifstream fin(DEVICES_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 8) {
            devices.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], parts[7] });
        }
    }

    if (devices.empty()) {
        devices = createDefaultDevices();
        saveDevices(devices);
    }

    return devices;
}

vector<Reservation> loadReservations() {
    vector<Reservation> reservations;

    if (!fileExists(RESERVATIONS_FILE)) {
        reservations = createDefaultReservations();
        saveReservations(reservations);
        return reservations;
    }

    ifstream fin(RESERVATIONS_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 8) {
            reservations.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], parts[7] });
        }
    }

    if (reservations.empty()) {
        reservations = createDefaultReservations();
        saveReservations(reservations);
    }

    return reservations;
}

vector<UsageRecord> loadUsageRecords() {
    vector<UsageRecord> usageRecords;

    if (!fileExists(USAGE_FILE)) {
        ofstream fout(USAGE_FILE.c_str());
        return usageRecords;
    }

    ifstream fin(USAGE_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 9) {
            usageRecords.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], parts[7], parts[8] });
        }
    }

    return usageRecords;
}

vector<Repair> loadRepairs() {
    vector<Repair> repairs;

    if (!fileExists(REPAIRS_FILE)) {
        repairs = createDefaultRepairs();
        saveRepairs(repairs);
        return repairs;
    }

    ifstream fin(REPAIRS_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 10) {
            repairs.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4], parts[5], parts[6], parts[7], parts[8], parts[9] });
        }
    }

    if (repairs.empty()) {
        repairs = createDefaultRepairs();
        saveRepairs(repairs);
    }

    return repairs;
}

vector<Material> loadMaterials() {
    vector<Material> materials;

    if (!fileExists(MATERIALS_FILE)) {
        materials = createDefaultMaterials();
        saveMaterials(materials);
        return materials;
    }

    ifstream fin(MATERIALS_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 5 && isNonNegativeIntegerText(parts[2]) && isNonNegativeIntegerText(parts[3])) {
            materials.push_back({ parts[0], parts[1], stringToInt(parts[2]), stringToInt(parts[3]), parts[4] });
        }
    }

    if (materials.empty()) {
        materials = createDefaultMaterials();
        saveMaterials(materials);
    }

    return materials;
}

vector<LogRecord> loadLogs() {
    vector<LogRecord> logs;

    if (!fileExists(LOGS_FILE)) {
        logs = createDefaultLogs();
        saveLogs(logs);
        return logs;
    }

    ifstream fin(LOGS_FILE.c_str());
    string line;
    bool firstLine = true;
    while (getline(fin, line)) {
        if (firstLine) {
            removeUtf8Bom(line);
            firstLine = false;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        vector<string> parts = split(line, '|');
        if (parts.size() == 5) {
            logs.push_back({ parts[0], parts[1], parts[2], parts[3], parts[4] });
        }
    }

    if (logs.empty()) {
        logs = createDefaultLogs();
        saveLogs(logs);
    }

    return logs;
}

bool reservationLess(const Reservation& a, const Reservation& b) {
    if (a.startTime != b.startTime) {
        return a.startTime < b.startTime;
    }
    return a.deviceId < b.deviceId;
}

int partitionReservations(vector<Reservation>& reservations, int left, int right) {
    // 快速排序分区：选择最右侧记录作为基准，把较小记录移动到基准左侧。
    // 单次分区时间复杂度为 O(n)，只使用常数级临时变量。
    Reservation pivot = reservations[right];
    int smallIndex = left - 1;

    for (int i = left; i < right; i++) {
        if (reservationLess(reservations[i], pivot)) {
            smallIndex++;
            Reservation temp = reservations[smallIndex];
            reservations[smallIndex] = reservations[i];
            reservations[i] = temp;
        }
    }

    Reservation temp = reservations[smallIndex + 1];
    reservations[smallIndex + 1] = reservations[right];
    reservations[right] = temp;
    return smallIndex + 1;
}

void quickSortReservations(vector<Reservation>& reservations, int left, int right) {
    // 经典快速排序算法。
    // 排序规则：先按预约开始时间升序，如果开始时间相同，再按设备编号升序。
    // 平均时间复杂度 O(nlogn)，最坏时间复杂度 O(n^2)，递归栈空间复杂度平均 O(logn)。
    if (left >= right) {
        return;
    }

    int pivotIndex = partitionReservations(reservations, left, right);
    quickSortReservations(reservations, left, pivotIndex - 1);
    quickSortReservations(reservations, pivotIndex + 1, right);
}

void quickSortReservations(vector<Reservation>& reservations) {
    if (!reservations.empty()) {
        quickSortReservations(reservations, 0, (int)reservations.size() - 1);
    }
}

bool isActiveReservationStatus(const string& status) {
    return status == "待审核" || status == "已通过";
}

bool isStatisticReservationStatus(const string& status) {
    return status == "已通过" || status == "已完成";
}

bool hasTimeConflictExcept(const vector<Reservation>& reservations, const string& deviceId, const string& newStart, const string& newEnd, const string& ignoredReservationId) {
    // 预约时间冲突检测算法。
    // 只检查同一台设备，并且只检查“待审核”和“已通过”的预约。
    // 两个时间段不冲突的条件是：新结束时间 <= 已有开始时间，或 新开始时间 >= 已有结束时间。
    // 只要不满足“不冲突条件”，就说明两个时间段有重叠。
    // 时间复杂度 O(n)，空间复杂度 O(1)。
    for (size_t i = 0; i < reservations.size(); i++) {
        const Reservation& old = reservations[i];
        if (!ignoredReservationId.empty() && old.id == ignoredReservationId) {
            continue;
        }
        if (old.deviceId != deviceId) {
            continue;
        }
        if (!isActiveReservationStatus(old.status)) {
            continue;
        }

        bool noConflict = (newEnd <= old.startTime) || (newStart >= old.endTime);
        if (!noConflict) {
            return true;
        }
    }
    return false;
}

bool hasTimeConflict(const vector<Reservation>& reservations, const string& deviceId, const string& newStart, const string& newEnd) {
    return hasTimeConflictExcept(reservations, deviceId, newStart, newEnd, "");
}

string makeReservationId(const vector<Reservation>& reservations) {
    string prefix = "YY" + currentDateCompact();
    int maxNumber = 0;

    for (size_t i = 0; i < reservations.size(); i++) {
        const string& id = reservations[i].id;
        if (id.size() >= prefix.size() + 4 && id.substr(0, prefix.size()) == prefix) {
            string numberPart = id.substr(prefix.size());
            bool allDigits = true;
            for (size_t j = 0; j < numberPart.size(); j++) {
                if (!isDigitChar(numberPart[j])) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int number = stringToInt(numberPart);
                if (number > maxNumber) {
                    maxNumber = number;
                }
            }
        }
    }

    return prefix + fourDigitNumber(maxNumber + 1);
}

string makeUsageId(const vector<UsageRecord>& usageRecords) {
    int maxNumber = 0;

    for (size_t i = 0; i < usageRecords.size(); i++) {
        const string& id = usageRecords[i].id;
        if (id.size() >= 2 && id[0] == 'U') {
            string numberPart = id.substr(1);
            bool allDigits = true;
            for (size_t j = 0; j < numberPart.size(); j++) {
                if (!isDigitChar(numberPart[j])) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int number = stringToInt(numberPart);
                if (number > maxNumber) {
                    maxNumber = number;
                }
            }
        }
    }

    stringstream ss;
    ss << "U" << setw(3) << setfill('0') << maxNumber + 1;
    return ss.str();
}

string makeRepairId(const vector<Repair>& repairs) {
    string prefix = "BX" + currentDateCompact();
    int maxNumber = 0;

    for (size_t i = 0; i < repairs.size(); i++) {
        const string& id = repairs[i].id;
        if (id.size() >= prefix.size() + 4 && id.substr(0, prefix.size()) == prefix) {
            string numberPart = id.substr(prefix.size());
            bool allDigits = true;
            for (size_t j = 0; j < numberPart.size(); j++) {
                if (!isDigitChar(numberPart[j])) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int number = stringToInt(numberPart);
                if (number > maxNumber) {
                    maxNumber = number;
                }
            }
        }
    }

    return prefix + fourDigitNumber(maxNumber + 1);
}

string makeMaterialId(const vector<Material>& materials) {
    int maxNumber = 0;

    for (size_t i = 0; i < materials.size(); i++) {
        const string& id = materials[i].id;
        if (id.size() >= 2 && id[0] == 'M') {
            string numberPart = id.substr(1);
            bool allDigits = true;
            for (size_t j = 0; j < numberPart.size(); j++) {
                if (!isDigitChar(numberPart[j])) {
                    allDigits = false;
                    break;
                }
            }
            if (allDigits) {
                int number = stringToInt(numberPart);
                if (number > maxNumber) {
                    maxNumber = number;
                }
            }
        }
    }

    stringstream ss;
    ss << "M" << setw(3) << setfill('0') << maxNumber + 1;
    return ss.str();
}

void showDevices(const vector<Device>& devices) {
    cout << "\n========== 设备列表 ==========" << endl;
    for (size_t i = 0; i < devices.size(); i++) {
        const Device& d = devices[i];
        cout << "设备编号：" << d.id
             << " | 名称：" << d.name
             << " | 型号：" << d.model
             << " | 类型：" << d.type
             << " | 状态：" << d.status
             << " | 位置：" << d.location
             << " | 购入日期：" << d.purchaseDate << endl;
        cout << "使用规则：" << d.rule << endl;
        cout << "----------------------------------------" << endl;
    }
}

void showOneDevice(const Device& d) {
    cout << "设备编号：" << d.id
         << " | 名称：" << d.name
         << " | 型号：" << d.model
         << " | 类型：" << d.type
         << " | 状态：" << d.status
         << " | 位置：" << d.location
         << " | 购入日期：" << d.purchaseDate << endl;
    cout << "使用规则：" << d.rule << endl;
    cout << "----------------------------------------" << endl;
}

void queryDevices(const vector<Device>& devices) {
    cout << "\n========== 设备查询 ==========" << endl;
    cout << "1. 按设备编号查询" << endl;
    cout << "2. 按设备名称查询" << endl;
    cout << "3. 按设备状态查询" << endl;
    cout << "4. 按设备类型查询" << endl;
    cout << "0. 取消查询" << endl;
    cout << "请选择：";

    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "0") {
        cout << "已取消查询。" << endl;
        return;
    }

    string keyword;
    cout << "请输入查询关键字：";
    getline(cin, keyword);
    keyword = trim(keyword);
    if (keyword.empty()) {
        cout << "查询失败：关键字不能为空。" << endl;
        return;
    }

    if (choice == "1") {
        keyword = normalizeDeviceId(keyword);
    }

    bool found = false;
    cout << "\n========== 查询结果 ==========" << endl;
    for (size_t i = 0; i < devices.size(); i++) {
        const Device& d = devices[i];
        bool match = false;

        if (choice == "1") {
            match = d.id == keyword;
        } else if (choice == "2") {
            match = d.name.find(keyword) != string::npos;
        } else if (choice == "3") {
            match = d.status == keyword;
        } else if (choice == "4") {
            match = d.type.find(keyword) != string::npos;
        } else {
            cout << "输入无效，查询已取消。" << endl;
            return;
        }

        if (match) {
            found = true;
            showOneDevice(d);
        }
    }

    if (!found) {
        cout << "没有找到符合条件的设备。" << endl;
    }
}

void addDevice(vector<Device>& devices, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以添加设备。" << endl;
        return;
    }

    cout << "\n========== 添加设备 ==========" << endl;
    cout << "设备编号将自动生成。输入内容不能包含 | 符号。" << endl;

    Device newDevice;
    newDevice.id = makeDeviceId(devices);

    if (!inputRequiredText("请输入设备名称：", newDevice.name)) {
        return;
    }
    if (!inputRequiredText("请输入设备型号：", newDevice.model)) {
        return;
    }
    if (!inputRequiredText("请输入设备类型：", newDevice.type)) {
        return;
    }

    newDevice.status = chooseDeviceStatus(false);
    if (newDevice.status.empty()) {
        cout << "添加失败：设备状态选择无效。" << endl;
        return;
    }

    if (!inputRequiredText("请输入所在位置：", newDevice.location)) {
        return;
    }
    if (!inputRequiredText("请输入使用规则：", newDevice.rule)) {
        return;
    }
    if (!inputRequiredText("请输入购入日期（格式：2026-06-16）：", newDevice.purchaseDate)) {
        return;
    }
    if (!isValidPurchaseDate(newDevice.purchaseDate)) {
        cout << "添加失败：购入日期格式错误。" << endl;
        return;
    }

    devices.push_back(newDevice);
    if (!saveDevices(devices)) {
        devices.pop_back();
        cout << "添加失败：devices.txt 保存失败。" << endl;
        return;
    }

    cout << "添加成功，设备编号：" << newDevice.id << endl;
    writeLog(currentUser, "添加设备", "设备编号：" + newDevice.id + "，设备名称：" + newDevice.name);
}

void modifyDevice(vector<Device>& devices, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以修改设备信息。" << endl;
        return;
    }

    cout << "\n========== 修改设备 ==========" << endl;
    string deviceId;
    cout << "请输入要修改的设备编号（输入 0 取消）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已取消修改。" << endl;
        return;
    }

    Device* device = findDevice(devices, deviceId);
    if (device == NULL) {
        cout << "修改失败：设备不存在。" << endl;
        return;
    }

    cout << "当前设备信息：" << endl;
    showOneDevice(*device);
    cout << "逐项输入新内容，直接回车表示保留原值。设备编号不能修改。" << endl;

    Device backup = *device;
    string input;

    cout << "设备名称（原值：" << device->name << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *device = backup;
            cout << "修改失败：设备名称不能包含 | 符号。" << endl;
            return;
        }
        device->name = input;
    }

    cout << "设备型号（原值：" << device->model << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *device = backup;
            cout << "修改失败：设备型号不能包含 | 符号。" << endl;
            return;
        }
        device->model = input;
    }

    cout << "设备类型（原值：" << device->type << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *device = backup;
            cout << "修改失败：设备类型不能包含 | 符号。" << endl;
            return;
        }
        device->type = input;
    }

    cout << "设备状态（原值：" << device->status << "，可填：空闲/已预约/使用中/维护中/故障）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (!isValidDeviceStatus(input)) {
            *device = backup;
            cout << "修改失败：设备状态无效。" << endl;
            return;
        }
        device->status = input;
    }

    cout << "所在位置（原值：" << device->location << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *device = backup;
            cout << "修改失败：所在位置不能包含 | 符号。" << endl;
            return;
        }
        device->location = input;
    }

    cout << "使用规则（原值：" << device->rule << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *device = backup;
            cout << "修改失败：使用规则不能包含 | 符号。" << endl;
            return;
        }
        device->rule = input;
    }

    cout << "购入日期（原值：" << device->purchaseDate << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (!isValidPurchaseDate(input)) {
            *device = backup;
            cout << "修改失败：购入日期格式错误。" << endl;
            return;
        }
        device->purchaseDate = input;
    }

    if (!saveDevices(devices)) {
        *device = backup;
        cout << "修改失败：devices.txt 保存失败。" << endl;
        return;
    }

    cout << "修改成功。" << endl;
    writeLog(currentUser, "修改设备", "设备编号：" + device->id + "，设备名称：" + device->name);
}

void deleteDevice(vector<Device>& devices, const vector<Reservation>& reservations, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以删除设备。" << endl;
        return;
    }

    cout << "\n========== 删除设备 ==========" << endl;
    string deviceId;
    cout << "请输入要删除的设备编号（输入 0 取消）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已取消删除。" << endl;
        return;
    }

    int index = -1;
    for (size_t i = 0; i < devices.size(); i++) {
        if (devices[i].id == deviceId) {
            index = (int)i;
            break;
        }
    }

    if (index == -1) {
        cout << "删除失败：设备不存在。" << endl;
        return;
    }

    if (deviceHasReservation(reservations, deviceId)) {
        cout << "删除失败：该设备已有预约记录，不能删除。" << endl;
        return;
    }

    cout << "将删除以下设备：" << endl;
    showOneDevice(devices[index]);
    cout << "确认删除请输入 Y：";
    string confirm;
    getline(cin, confirm);
    confirm = trim(confirm);
    if (confirm != "Y" && confirm != "y") {
        cout << "已取消删除。" << endl;
        return;
    }

    Device backup = devices[index];
    devices.erase(devices.begin() + index);
    if (!saveDevices(devices)) {
        devices.insert(devices.begin() + index, backup);
        cout << "删除失败：devices.txt 保存失败。" << endl;
        return;
    }

    cout << "删除成功。" << endl;
    writeLog(currentUser, "删除设备", "设备编号：" + backup.id + "，设备名称：" + backup.name);
}

void changeDeviceStatus(vector<Device>& devices, const User& currentUser) {
    if (!isAdmin(currentUser) && !isTeacher(currentUser)) {
        cout << "权限不足：只有管理员和教师可以修改设备状态。" << endl;
        return;
    }

    cout << "\n========== 修改设备状态 ==========" << endl;
    string deviceId;
    cout << "请输入设备编号（输入 0 取消）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已取消修改状态。" << endl;
        return;
    }

    Device* device = findDevice(devices, deviceId);
    if (device == NULL) {
        cout << "修改失败：设备不存在。" << endl;
        return;
    }

    cout << "当前设备：" << device->id << " " << device->name
         << "，当前状态：" << device->status << endl;

    string newStatus = chooseDeviceStatus(isTeacher(currentUser));
    if (newStatus.empty()) {
        cout << "修改失败：状态选择无效。" << endl;
        return;
    }

    string oldStatus = device->status;
    device->status = newStatus;
    if (!saveDevices(devices)) {
        device->status = oldStatus;
        cout << "修改失败：devices.txt 保存失败。" << endl;
        return;
    }

    cout << "修改成功，设备状态已改为“" << newStatus << "”。" << endl;
    writeLog(currentUser, "修改设备状态", "设备编号：" + device->id + "，新状态：" + newStatus);
}

void showReservations(const vector<Reservation>& reservations, const User& currentUser) {
    vector<Reservation> visibleReservations;

    for (size_t i = 0; i < reservations.size(); i++) {
        if (currentUser.role == "学生" && reservations[i].username != currentUser.username) {
            continue;
        }
        visibleReservations.push_back(reservations[i]);
    }

    quickSortReservations(visibleReservations);

    cout << "\n========== 预约列表 ==========" << endl;
    cout << "排序规则：按开始时间升序，开始时间相同再按设备编号排序。" << endl;

    if (visibleReservations.empty()) {
        cout << "暂无可查看的预约记录。" << endl;
        return;
    }

    for (size_t i = 0; i < visibleReservations.size(); i++) {
        const Reservation& r = visibleReservations[i];
        cout << "预约编号：" << r.id
             << " | 设备编号：" << r.deviceId
             << " | 预约人：" << r.username
             << " | 时间：" << r.startTime << " 至 " << r.endTime
             << " | 状态：" << r.status << endl;
        cout << "用途：" << r.purpose << " | 联系电话：" << r.phone << endl;
        cout << "----------------------------------------" << endl;
    }
}

bool checkReservationTime(const string& startTime, const string& endTime) {
    DateTime startDt;
    DateTime endDt;

    if (!parseDateTime(startTime, startDt) || !parseDateTime(endTime, endDt)) {
        cout << "时间格式错误，正确格式示例：2026-06-16 09:00" << endl;
        return false;
    }

    if (!isSameDay(startDt, endDt)) {
        cout << "预约失败：预约不允许跨天。" << endl;
        return false;
    }

    if (toTimeT(endDt) <= toTimeT(startDt)) {
        cout << "预约失败：结束时间必须晚于开始时间。" << endl;
        return false;
    }

    return true;
}

void showAlgorithmTheory() {
    cout << "\n========== 算法说明 ==========" << endl;
    cout << "1. 预约时间冲突检测算法" << endl;
    cout << "   适用场景：新增预约、审核学生预约时，判断同一设备同一时间段是否被占用。" << endl;
    cout << "   检测范围：只检查同一设备，并且只检查“待审核”和“已通过”的预约。" << endl;
    cout << "   判断公式：如果 新结束时间 <= 已有开始时间，或者 新开始时间 >= 已有结束时间，则不冲突；否则冲突。" << endl;
    cout << "   时间复杂度：O(n)，n 为预约记录数；空间复杂度：O(1)。" << endl;
    cout << endl;
    cout << "2. 快速排序算法" << endl;
    cout << "   适用场景：查看预约、审核预约、取消预约、确认完成前，对预约记录进行排序展示。" << endl;
    cout << "   排序规则：按预约开始时间升序；开始时间相同，再按设备编号升序。" << endl;
    cout << "   平均时间复杂度：O(nlogn)；最坏时间复杂度：O(n^2)；平均递归空间复杂度：O(logn)。" << endl;
    cout << endl;
    cout << "3. 使用率统计算法" << endl;
    cout << "   适用场景：统计最近 7 天设备使用小时数和使用率。" << endl;
    cout << "   计算规则：根据 usage.txt 中实际使用时间计算，跨统计边界时只统计重叠部分。" << endl;
    cout << "   使用率公式：使用小时数 / 168 * 100%。" << endl;
}

void demoReservationConflict(const vector<Device>& devices, const vector<Reservation>& reservations) {
    cout << "\n========== 预约冲突检测演示 ==========" << endl;
    cout << "说明：本功能只演示算法，不新增预约，也不会保存任何文件。" << endl;

    string deviceId;
    cout << "请输入设备编号（例如 D001，输入 0 返回）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已返回算法菜单。" << endl;
        return;
    }

    const Device* device = NULL;
    for (size_t i = 0; i < devices.size(); i++) {
        if (devices[i].id == deviceId) {
            device = &devices[i];
            break;
        }
    }
    if (device == NULL) {
        cout << "检测失败：设备不存在。" << endl;
        return;
    }

    string startTime;
    string endTime;
    cout << "请输入开始时间（格式：2026-06-16 09:00）：";
    getline(cin, startTime);
    startTime = trim(startTime);

    cout << "请输入结束时间（格式：2026-06-16 11:00）：";
    getline(cin, endTime);
    endTime = trim(endTime);

    if (!checkReservationTime(startTime, endTime)) {
        return;
    }

    cout << "\n参与检测的同设备有效预约如下：" << endl;
    bool hasActive = false;
    for (size_t i = 0; i < reservations.size(); i++) {
        const Reservation& old = reservations[i];
        if (old.deviceId == deviceId && isActiveReservationStatus(old.status)) {
            hasActive = true;
            cout << old.id << " | " << old.deviceId
                 << " | " << old.startTime << " 至 " << old.endTime
                 << " | 状态：" << old.status << endl;
        }
    }
    if (!hasActive) {
        cout << "当前设备没有“待审核”或“已通过”的预约。" << endl;
    }

    bool conflict = hasTimeConflict(reservations, deviceId, startTime, endTime);
    cout << "\n检测结果：";
    if (conflict) {
        cout << "发生时间冲突，不能预约。" << endl;
    } else {
        cout << "没有时间冲突，可以预约。" << endl;
    }
}

void demoQuickSortReservations(const vector<Reservation>& reservations) {
    cout << "\n========== 快速排序演示 ==========" << endl;
    cout << "说明：本功能复制预约数组后排序，只展示结果，不修改 reservations.txt。" << endl;

    if (reservations.empty()) {
        cout << "暂无预约数据，无法演示排序。" << endl;
        return;
    }

    vector<Reservation> sortedReservations = reservations;
    quickSortReservations(sortedReservations);

    cout << "排序规则：按开始时间升序；开始时间相同，再按设备编号升序。" << endl;
    cout << "排序后前 10 条预约记录：" << endl;
    int showCount = (sortedReservations.size() < 10) ? (int)sortedReservations.size() : 10;
    for (int i = 0; i < showCount; i++) {
        const Reservation& r = sortedReservations[i];
        cout << i + 1 << ". " << r.id
             << " | 设备：" << r.deviceId
             << " | 时间：" << r.startTime << " 至 " << r.endTime
             << " | 状态：" << r.status << endl;
    }
}

void showAlgorithmMenu(const vector<Device>& devices, const vector<Reservation>& reservations) {
    while (true) {
        cout << "\n========== 算法说明与演示 ==========" << endl;
        cout << "1. 查看算法说明" << endl;
        cout << "2. 预约冲突检测演示" << endl;
        cout << "3. 快速排序演示" << endl;
        cout << "0. 返回登录首页" << endl;
        cout << "请选择：";

        string choice;
        getline(cin, choice);
        choice = trim(choice);

        if (choice == "1") {
            showAlgorithmTheory();
        } else if (choice == "2") {
            demoReservationConflict(devices, reservations);
        } else if (choice == "3") {
            demoQuickSortReservations(reservations);
        } else if (choice == "0") {
            break;
        } else {
            cout << "输入无效，请重新选择。" << endl;
        }
    }
}

void addReservation(vector<Device>& devices, vector<Reservation>& reservations, const User& currentUser) {
    cout << "\n========== 新增预约 ==========" << endl;

    string deviceId;
    cout << "请输入设备编号（例如 D001，输入 0 取消）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已取消新增预约。" << endl;
        return;
    }

    Device* device = findDevice(devices, deviceId);
    if (device == NULL) {
        cout << "预约失败：设备不存在。" << endl;
        return;
    }

    if (device->status == "维护中" || device->status == "故障") {
        cout << "预约失败：该设备当前状态为“" << device->status << "”，不能预约。" << endl;
        return;
    }

    string startTime;
    string endTime;
    string purpose;
    string phone;

    cout << "请输入开始时间（格式：2026-06-16 09:00）：";
    getline(cin, startTime);
    startTime = trim(startTime);

    cout << "请输入结束时间（格式：2026-06-16 11:00）：";
    getline(cin, endTime);
    endTime = trim(endTime);

    if (!checkReservationTime(startTime, endTime)) {
        return;
    }

    cout << "请输入预约用途：";
    getline(cin, purpose);
    purpose = trim(purpose);
    if (purpose.empty()) {
        cout << "预约失败：预约用途不能为空。" << endl;
        return;
    }
    if (containsSeparator(purpose)) {
        cout << "预约失败：预约用途不能包含 | 符号。" << endl;
        return;
    }

    cout << "请输入联系电话（11 位数字，以 1 开头）：";
    getline(cin, phone);
    phone = trim(phone);
    if (!isValidPhone(phone)) {
        cout << "预约失败：联系电话必须是 11 位数字，并且以 1 开头。" << endl;
        return;
    }

    if (hasTimeConflict(reservations, deviceId, startTime, endTime)) {
        cout << "预约失败：该设备在此时间段已有预约，发生时间冲突。" << endl;
        return;
    }

    Reservation newReservation;
    newReservation.id = makeReservationId(reservations);
    newReservation.deviceId = deviceId;
    newReservation.username = currentUser.username;
    newReservation.startTime = startTime;
    newReservation.endTime = endTime;
    newReservation.purpose = purpose;
    newReservation.phone = phone;
    newReservation.status = (currentUser.role == "学生") ? "待审核" : "已通过";

    string oldDeviceStatus = device->status;
    if (currentUser.role == "教师" || currentUser.role == "管理员") {
        device->status = "已预约";
        if (!saveDevices(devices)) {
            device->status = oldDeviceStatus;
            cout << "设备状态保存失败，请检查 devices.txt 是否可以写入。" << endl;
            return;
        }
    }

    reservations.push_back(newReservation);
    if (!saveReservations(reservations)) {
        reservations.pop_back();
        if (currentUser.role == "教师" || currentUser.role == "管理员") {
            device->status = oldDeviceStatus;
            saveDevices(devices);
        }
        cout << "预约保存失败，请检查 reservations.txt 是否可以写入。" << endl;
        return;
    }

    cout << "预约成功！预约编号：" << newReservation.id
         << "，预约状态：" << newReservation.status << endl;
    if (currentUser.role == "教师" || currentUser.role == "管理员") {
        cout << "设备状态已自动更新为：已预约" << endl;
    }
    writeLog(currentUser, "提交预约", "预约编号：" + newReservation.id + "，设备编号：" + newReservation.deviceId + "，状态：" + newReservation.status);
}

void showUsageRecords(const vector<UsageRecord>& usageRecords, const User& currentUser) {
    cout << "\n========== 使用记录 ==========" << endl;

    bool hasRecord = false;
    for (size_t i = 0; i < usageRecords.size(); i++) {
        const UsageRecord& u = usageRecords[i];
        if (isStudent(currentUser) && u.username != currentUser.username) {
            continue;
        }

        hasRecord = true;
        cout << "记录编号：" << u.id
             << " | 预约编号：" << u.reservationId
             << " | 设备：" << u.deviceId << " " << u.deviceName
             << " | 使用人：" << u.username << endl;
        cout << "实际时间：" << u.actualStart << " 至 " << u.actualEnd
             << " | 确认人：" << u.confirmer << endl;
        cout << "使用说明：" << u.description << endl;
        cout << "----------------------------------------" << endl;
    }

    if (!hasRecord) {
        cout << "暂无可查看的使用记录。" << endl;
    }
}

void showOneRepair(const Repair& repair) {
    cout << "报修编号：" << repair.id
         << " | 设备：" << repair.deviceId << " " << repair.deviceName
         << " | 报修人：" << repair.reporter
         << " | 故障等级：" << repair.level
         << " | 状态：" << repair.status << endl;
    cout << "报修时间：" << repair.reportTime
         << " | 联系电话：" << repair.phone << endl;
    cout << "故障原因：" << repair.reason << endl;
    cout << "处理结果：" << repair.result << endl;
    cout << "----------------------------------------" << endl;
}

void showRepairs(const vector<Repair>& repairs, const User& currentUser) {
    cout << "\n========== 报修记录 ==========" << endl;
    cout << "1. 查看全部可见报修" << endl;
    cout << "2. 按处理状态筛选" << endl;
    cout << "3. 按故障等级筛选" << endl;
    cout << "0. 取消查看" << endl;
    cout << "请选择：";

    string choice;
    getline(cin, choice);
    choice = trim(choice);
    if (choice == "0") {
        cout << "已取消查看报修。" << endl;
        return;
    }

    string filterValue;
    if (choice == "2") {
        cout << "请输入处理状态（未处理/已处理）：";
        getline(cin, filterValue);
        filterValue = trim(filterValue);
        if (filterValue != "未处理" && filterValue != "已处理") {
            cout << "筛选失败：处理状态无效。" << endl;
            return;
        }
    } else if (choice == "3") {
        cout << "请输入故障等级（一般/较重/严重）：";
        getline(cin, filterValue);
        filterValue = trim(filterValue);
        if (!isValidRepairLevel(filterValue)) {
            cout << "筛选失败：故障等级无效。" << endl;
            return;
        }
    } else if (choice != "1") {
        cout << "输入无效，已取消查看报修。" << endl;
        return;
    }

    bool hasRecord = false;
    cout << "\n========== 报修列表 ==========" << endl;
    for (size_t i = 0; i < repairs.size(); i++) {
        const Repair& repair = repairs[i];
        if (isStudent(currentUser) && repair.reporter != currentUser.username) {
            continue;
        }
        if (choice == "2" && repair.status != filterValue) {
            continue;
        }
        if (choice == "3" && repair.level != filterValue) {
            continue;
        }

        hasRecord = true;
        showOneRepair(repair);
    }

    if (!hasRecord) {
        cout << "没有符合条件的报修记录。" << endl;
    }
}

void submitRepair(vector<Device>& devices, vector<Repair>& repairs, const User& currentUser) {
    if (!isStudent(currentUser)) {
        cout << "权限不足：本阶段只有学生可以提交故障报修。" << endl;
        return;
    }

    cout << "\n========== 提交故障报修 ==========" << endl;
    string deviceId;
    cout << "请输入设备编号（输入 0 取消）：";
    getline(cin, deviceId);
    deviceId = normalizeDeviceId(deviceId);
    if (deviceId == "0") {
        cout << "已取消报修。" << endl;
        return;
    }

    Device* device = findDevice(devices, deviceId);
    if (device == NULL) {
        cout << "报修失败：设备不存在。" << endl;
        return;
    }

    string reason;
    if (!inputRequiredText("请输入故障原因：", reason)) {
        return;
    }

    string level = chooseRepairLevel();
    if (level.empty()) {
        cout << "报修失败：故障等级选择无效。" << endl;
        return;
    }

    string phone;
    cout << "请输入联系电话（11 位数字，以 1 开头）：";
    getline(cin, phone);
    phone = trim(phone);
    if (!isValidPhone(phone)) {
        cout << "报修失败：联系电话格式错误。" << endl;
        return;
    }

    Repair newRepair;
    newRepair.id = makeRepairId(repairs);
    newRepair.deviceId = device->id;
    newRepair.deviceName = device->name;
    newRepair.reporter = currentUser.username;
    newRepair.reason = reason;
    newRepair.level = level;
    newRepair.phone = phone;
    newRepair.reportTime = currentDateTimeText();
    newRepair.status = "未处理";
    newRepair.result = "未处理";

    string oldDeviceStatus = device->status;
    device->status = "故障";
    if (!saveDevices(devices)) {
        device->status = oldDeviceStatus;
        cout << "报修失败：devices.txt 保存失败。" << endl;
        return;
    }

    repairs.push_back(newRepair);
    if (!saveRepairs(repairs)) {
        repairs.pop_back();
        device->status = oldDeviceStatus;
        saveDevices(devices);
        cout << "报修失败：repairs.txt 保存失败。" << endl;
        return;
    }

    cout << "报修提交成功，报修编号：" << newRepair.id << endl;
    cout << "设备状态已自动更新为“故障”。" << endl;
    writeLog(currentUser, "提交报修", "报修编号：" + newRepair.id + "，设备编号：" + newRepair.deviceId + "，等级：" + newRepair.level);
}

void processRepair(vector<Device>& devices, vector<Repair>& repairs, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以处理报修。" << endl;
        return;
    }

    vector<Repair> pendingRepairs;
    for (size_t i = 0; i < repairs.size(); i++) {
        if (repairs[i].status == "未处理") {
            pendingRepairs.push_back(repairs[i]);
        }
    }

    cout << "\n========== 处理报修 ==========" << endl;
    if (pendingRepairs.empty()) {
        cout << "暂无未处理报修。" << endl;
        return;
    }

    for (size_t i = 0; i < pendingRepairs.size(); i++) {
        showOneRepair(pendingRepairs[i]);
    }

    string repairId;
    cout << "请输入要处理的报修编号（输入 0 取消）：";
    getline(cin, repairId);
    repairId = trim(repairId);
    if (repairId == "0") {
        cout << "已取消处理报修。" << endl;
        return;
    }

    Repair* repair = findRepair(repairs, repairId);
    if (repair == NULL) {
        cout << "处理失败：报修编号不存在。" << endl;
        return;
    }
    if (repair->status != "未处理") {
        cout << "处理失败：只有“未处理”的报修可以处理。" << endl;
        return;
    }

    Device* device = findDevice(devices, repair->deviceId);
    if (device == NULL) {
        cout << "处理失败：报修对应的设备不存在。" << endl;
        return;
    }

    string result;
    if (!inputRequiredText("请输入处理结果：", result)) {
        return;
    }

    string newDeviceStatus = chooseRepairDeviceStatusAfterProcess();
    if (newDeviceStatus.empty()) {
        cout << "处理失败：设备状态选择无效。" << endl;
        return;
    }

    Repair backupRepair = *repair;
    string oldDeviceStatus = device->status;
    repair->status = "已处理";
    repair->result = result;
    device->status = newDeviceStatus;

    if (!saveRepairs(repairs)) {
        *repair = backupRepair;
        device->status = oldDeviceStatus;
        cout << "处理失败：repairs.txt 保存失败。" << endl;
        return;
    }
    if (!saveDevices(devices)) {
        *repair = backupRepair;
        device->status = oldDeviceStatus;
        saveRepairs(repairs);
        cout << "处理失败：devices.txt 保存失败。" << endl;
        return;
    }

    cout << "处理成功：报修状态已改为“已处理”，设备状态已改为“" << newDeviceStatus << "”。" << endl;
    writeLog(currentUser, "处理报修", "报修编号：" + repair->id + "，设备编号：" + repair->deviceId + "，设备状态：" + newDeviceStatus);
}

void showOneMaterial(const Material& material) {
    cout << "耗材编号：" << material.id
         << " | 名称：" << material.name
         << " | 当前库存：" << material.stock
         << " | 报警阈值：" << material.threshold;

    if (material.stock <= material.threshold) {
        cout << " | 库存不足";
    }

    cout << endl;
    cout << "备注：" << material.note << endl;
    cout << "----------------------------------------" << endl;
}

void showMaterials(const vector<Material>& materials, const User& currentUser) {
    if (!isAdmin(currentUser) && !isTeacher(currentUser)) {
        cout << "权限不足：学生不能查看耗材库存。" << endl;
        return;
    }

    cout << "\n========== 耗材库存 ==========" << endl;
    if (materials.empty()) {
        cout << "暂无耗材数据。" << endl;
        return;
    }

    for (size_t i = 0; i < materials.size(); i++) {
        showOneMaterial(materials[i]);
    }
}

void addMaterial(vector<Material>& materials, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以添加耗材。" << endl;
        return;
    }

    cout << "\n========== 添加耗材 ==========" << endl;
    cout << "耗材编号将自动生成。输入内容不能包含 | 符号。" << endl;

    Material material;
    material.id = makeMaterialId(materials);

    if (!inputRequiredText("请输入耗材名称：", material.name)) {
        return;
    }
    if (!readNonNegativeInt("请输入当前库存：", material.stock)) {
        return;
    }
    if (!readNonNegativeInt("请输入报警阈值：", material.threshold)) {
        return;
    }

    cout << "请输入备注（可直接回车）：";
    getline(cin, material.note);
    material.note = trim(material.note);
    if (material.note.empty()) {
        material.note = "无";
    }
    if (containsSeparator(material.note)) {
        cout << "添加失败：备注不能包含 | 符号。" << endl;
        return;
    }

    materials.push_back(material);
    if (!saveMaterials(materials)) {
        materials.pop_back();
        cout << "添加失败：materials.txt 保存失败。" << endl;
        return;
    }

    cout << "添加成功，耗材编号：" << material.id << endl;
    writeLog(currentUser, "添加耗材", "耗材编号：" + material.id + "，名称：" + material.name);
}

void modifyMaterial(vector<Material>& materials, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以修改耗材。" << endl;
        return;
    }

    cout << "\n========== 修改耗材 ==========" << endl;
    string materialId;
    cout << "请输入要修改的耗材编号（输入 0 取消）：";
    getline(cin, materialId);
    materialId = normalizeMaterialId(materialId);
    if (materialId == "0") {
        cout << "已取消修改。" << endl;
        return;
    }

    Material* material = findMaterial(materials, materialId);
    if (material == NULL) {
        cout << "修改失败：耗材不存在。" << endl;
        return;
    }

    cout << "当前耗材信息：" << endl;
    showOneMaterial(*material);
    cout << "逐项输入新内容，直接回车表示保留原值。耗材编号不能修改。" << endl;

    Material backup = *material;
    string input;

    cout << "耗材名称（原值：" << material->name << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *material = backup;
            cout << "修改失败：耗材名称不能包含 | 符号。" << endl;
            return;
        }
        material->name = input;
    }

    cout << "当前库存（原值：" << material->stock << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (!isNonNegativeIntegerText(input)) {
            *material = backup;
            cout << "修改失败：当前库存必须是非负整数。" << endl;
            return;
        }
        material->stock = stringToInt(input);
    }

    cout << "报警阈值（原值：" << material->threshold << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (!isNonNegativeIntegerText(input)) {
            *material = backup;
            cout << "修改失败：报警阈值必须是非负整数。" << endl;
            return;
        }
        material->threshold = stringToInt(input);
    }

    cout << "备注（原值：" << material->note << "）：";
    getline(cin, input);
    input = trim(input);
    if (!input.empty()) {
        if (containsSeparator(input)) {
            *material = backup;
            cout << "修改失败：备注不能包含 | 符号。" << endl;
            return;
        }
        material->note = input;
    }

    if (!saveMaterials(materials)) {
        *material = backup;
        cout << "修改失败：materials.txt 保存失败。" << endl;
        return;
    }

    cout << "修改成功。" << endl;
    writeLog(currentUser, "修改耗材", "耗材编号：" + material->id + "，名称：" + material->name);
}

vector<DeviceStatistic> buildStatistics(const vector<Device>& devices, const vector<Reservation>& reservations, const vector<UsageRecord>& usageRecords) {
    vector<DeviceStatistic> statistics;
    time_t nowTime = time(NULL);
    const int secondsPerDay = 24 * 60 * 60;
    time_t windowStart = nowTime - 7 * secondsPerDay;

    for (size_t i = 0; i < devices.size(); i++) {
        const Device& device = devices[i];
        DeviceStatistic item;
        item.deviceId = device.id;
        item.deviceName = device.name;
        item.deviceType = device.type;
        item.deviceStatus = device.status;
        item.reservationCount = 0;
        item.usageHours = 0.0;
        item.usageRate = 0.0;

        for (size_t j = 0; j < reservations.size(); j++) {
            const Reservation& reservation = reservations[j];
            if (reservation.deviceId != device.id) {
                continue;
            }
            if (!isStatisticReservationStatus(reservation.status)) {
                continue;
            }

            time_t startTime;
            if (textToTimeT(reservation.startTime, startTime) && isTimeInRecent7Days(startTime, nowTime)) {
                item.reservationCount++;
            }
        }

        for (size_t j = 0; j < usageRecords.size(); j++) {
            const UsageRecord& usage = usageRecords[j];
            if (usage.deviceId != device.id) {
                continue;
            }

            time_t usageStart;
            time_t usageEnd;
            if (!textToTimeT(usage.actualStart, usageStart) || !textToTimeT(usage.actualEnd, usageEnd)) {
                continue;
            }
            if (usageEnd <= usageStart) {
                continue;
            }

            // 只统计最近 7 天窗口内的实际使用时长。如果使用记录跨过边界，只计算重叠部分。
            time_t overlapStart = (usageStart < windowStart) ? windowStart : usageStart;
            time_t overlapEnd = (usageEnd > nowTime) ? nowTime : usageEnd;
            if (overlapEnd > overlapStart) {
                item.usageHours += difftime(overlapEnd, overlapStart) / 3600.0;
            }
        }

        item.usageRate = item.usageHours / 168.0 * 100.0;
        statistics.push_back(item);
    }

    return statistics;
}

void showStatisticsReport(const vector<Device>& devices, const vector<Reservation>& reservations, const vector<UsageRecord>& usageRecords, const User& currentUser) {
    if (isStudent(currentUser)) {
        cout << "权限不足：学生不能查看统计报表。" << endl;
        return;
    }

    vector<DeviceStatistic> statistics = buildStatistics(devices, reservations, usageRecords);

    cout << "\n========== 最近 7 天统计报表 ==========" << endl;
    cout << "说明：预约次数只统计“已通过、已完成”；使用小时根据 usage.txt 的实际使用时间计算。" << endl;

    if (statistics.empty()) {
        cout << "暂无统计数据。" << endl;
        return;
    }

    cout << fixed << setprecision(2);
    for (size_t i = 0; i < statistics.size(); i++) {
        const DeviceStatistic& s = statistics[i];
        cout << "设备编号：" << s.deviceId
             << " | 名称：" << s.deviceName
             << " | 类型：" << s.deviceType
             << " | 状态：" << s.deviceStatus << endl;
        cout << "预约次数：" << s.reservationCount
             << " | 使用小时：" << s.usageHours
             << " | 使用率：" << s.usageRate << "%" << endl;
        cout << "----------------------------------------" << endl;
    }
}

string csvEscape(const string& text) {
    bool needQuote = false;
    string result;

    for (size_t i = 0; i < text.size(); i++) {
        char ch = text[i];
        if (ch == '"' || ch == ',' || ch == '\n' || ch == '\r') {
            needQuote = true;
        }
        if (ch == '"') {
            result += "\"\"";
        } else {
            result += ch;
        }
    }

    if (needQuote) {
        return "\"" + result + "\"";
    }
    return result;
}

bool saveStatisticsCsv(const vector<DeviceStatistic>& statistics) {
    ofstream fout(STATISTICS_FILE.c_str());
    if (!fout.is_open()) {
        return false;
    }

    // 写入 UTF-8 BOM，方便 Windows Excel 直接识别中文。
    fout << "\xEF\xBB\xBF";
    fout << "设备编号,设备名称,设备类型,设备状态,预约次数,使用小时,使用率" << endl;

    fout << fixed << setprecision(2);
    for (size_t i = 0; i < statistics.size(); i++) {
        const DeviceStatistic& s = statistics[i];
        fout << csvEscape(s.deviceId) << ","
             << csvEscape(s.deviceName) << ","
             << csvEscape(s.deviceType) << ","
             << csvEscape(s.deviceStatus) << ","
             << s.reservationCount << ","
             << s.usageHours << ","
             << s.usageRate << "%" << endl;
    }

    return true;
}

void exportStatisticsReport(const vector<Device>& devices, const vector<Reservation>& reservations, const vector<UsageRecord>& usageRecords, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以导出统计报表。" << endl;
        return;
    }

    vector<DeviceStatistic> statistics = buildStatistics(devices, reservations, usageRecords);
    if (!saveStatisticsCsv(statistics)) {
        cout << "导出失败：statistics.csv 保存失败。" << endl;
        return;
    }

    cout << "导出成功：statistics.csv 已生成。" << endl;
    writeLog(currentUser, "导出统计报表", "导出文件：statistics.csv");
}

void showLogs(const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以查看操作日志。" << endl;
        return;
    }

    vector<LogRecord> logs = loadLogs();

    cout << "\n========== 操作日志 ==========" << endl;
    if (logs.empty()) {
        cout << "暂无日志记录。" << endl;
        return;
    }

    for (size_t i = 0; i < logs.size(); i++) {
        const LogRecord& log = logs[i];
        cout << "时间：" << log.time
             << " | 用户：" << log.username
             << " | 角色：" << log.role
             << " | 类型：" << log.type << endl;
        cout << "内容：" << log.content << endl;
        cout << "----------------------------------------" << endl;
    }
}

void backupDataFiles(const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以进行数据备份。" << endl;
        return;
    }

    cout << "\n========== 数据备份 ==========" << endl;

    string backupDir = BACKUP_FOLDER + "/backup_" + currentBackupTimestamp();
    if (!createDirectoryIfNeeded(BACKUP_FOLDER)) {
        cout << "备份失败：无法创建 backup 文件夹。" << endl;
        return;
    }
    if (!createDirectoryIfNeeded(backupDir)) {
        cout << "备份失败：无法创建备份子文件夹。" << endl;
        return;
    }

    vector<string> files;
    files.push_back(USERS_FILE);
    files.push_back(DEVICES_FILE);
    files.push_back(RESERVATIONS_FILE);
    files.push_back(REPAIRS_FILE);
    files.push_back(USAGE_FILE);
    files.push_back(MATERIALS_FILE);
    files.push_back(LOGS_FILE);

    int successCount = 0;
    int skipCount = 0;
    int failCount = 0;

    for (size_t i = 0; i < files.size(); i++) {
        string sourceFile = files[i];
        string targetFile = backupDir + "/" + sourceFile;

        if (!fileExists(sourceFile)) {
            cout << "跳过：" << sourceFile << " 不存在。" << endl;
            skipCount++;
            continue;
        }

        if (copyFileBinary(sourceFile, targetFile)) {
            cout << "已备份：" << sourceFile << endl;
            successCount++;
        } else {
            cout << "备份失败：" << sourceFile << endl;
            failCount++;
        }
    }

    cout << "备份目录：" << backupDir << endl;
    cout << "备份完成：成功 " << successCount
         << " 个，跳过 " << skipCount
         << " 个，失败 " << failCount << " 个。" << endl;

    if (failCount == 0) {
        writeLog(currentUser, "数据备份", "备份目录：" + backupDir);
    }
}

void registerUser(vector<User>& users) {
    cout << "\n========== 用户注册 ==========" << endl;
    cout << "新注册用户默认角色为“学生”，管理员账号不开放注册。" << endl;

    string username;
    cout << "请输入用户名（输入 0 取消）：";
    getline(cin, username);
    username = trim(username);
    if (username == "0") {
        cout << "已取消注册。" << endl;
        return;
    }
    if (!isValidUsername(username)) {
        cout << "注册失败：用户名不能为空，不能包含空格或 | 符号。" << endl;
        return;
    }
    if (username == "admin") {
        cout << "注册失败：admin 管理员账号不开放注册。" << endl;
        return;
    }
    if (findUser(users, username) != NULL) {
        cout << "注册失败：用户名已存在。" << endl;
        return;
    }

    string password;
    cout << "请输入密码（至少 6 位，不能全是空格）：";
    getline(cin, password);
    if (!isValidPassword(password)) {
        cout << "注册失败：密码至少 6 位，不能全是空格，不能包含 | 符号。" << endl;
        return;
    }

    string phone;
    cout << "请输入联系电话（11 位数字，以 1 开头）：";
    getline(cin, phone);
    phone = trim(phone);
    if (!isValidPhone(phone)) {
        cout << "注册失败：联系电话格式错误。" << endl;
        return;
    }

    User newUser;
    newUser.username = username;
    newUser.password = password;
    newUser.role = "学生";
    newUser.status = "正常";
    newUser.phone = phone;

    users.push_back(newUser);
    if (!saveUsers(users)) {
        users.pop_back();
        cout << "注册失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "注册成功，请返回登录。" << endl;
}

void changeOwnPassword(vector<User>& users, User& currentUser) {
    cout << "\n========== 修改我的密码 ==========" << endl;

    User* user = findUser(users, currentUser.username);
    if (user == NULL) {
        cout << "修改失败：当前用户不存在。" << endl;
        return;
    }

    string oldPassword;
    cout << "请输入旧密码：";
    getline(cin, oldPassword);
    if (oldPassword != user->password) {
        cout << "修改失败：旧密码错误。" << endl;
        return;
    }

    string newPassword;
    cout << "请输入新密码（至少 6 位，不能全是空格）：";
    getline(cin, newPassword);
    if (!isValidPassword(newPassword)) {
        cout << "修改失败：密码至少 6 位，不能全是空格，不能包含 | 符号。" << endl;
        return;
    }

    string oldSavedPassword = user->password;
    user->password = newPassword;
    currentUser.password = newPassword;
    if (!saveUsers(users)) {
        user->password = oldSavedPassword;
        currentUser.password = oldSavedPassword;
        cout << "修改失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "密码修改成功。" << endl;
    writeLog(currentUser, "修改密码", "用户修改自己的密码");
}

void showUsers(const vector<User>& users, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以查看用户列表。" << endl;
        return;
    }

    cout << "\n========== 用户列表 ==========" << endl;
    for (size_t i = 0; i < users.size(); i++) {
        cout << "用户名：" << users[i].username
             << " | 角色：" << users[i].role
             << " | 状态：" << users[i].status
             << " | 联系电话：" << users[i].phone << endl;
        cout << "----------------------------------------" << endl;
    }
}

void adminAddUser(vector<User>& users, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以添加用户。" << endl;
        return;
    }

    cout << "\n========== 添加用户 ==========" << endl;

    string username;
    cout << "请输入用户名（输入 0 取消）：";
    getline(cin, username);
    username = trim(username);
    if (username == "0") {
        cout << "已取消添加用户。" << endl;
        return;
    }
    if (!isValidUsername(username)) {
        cout << "添加失败：用户名不能为空，不能包含空格或 | 符号。" << endl;
        return;
    }
    if (username == "admin") {
        cout << "添加失败：admin 管理员账号不开放添加。" << endl;
        return;
    }
    if (findUser(users, username) != NULL) {
        cout << "添加失败：用户名已存在。" << endl;
        return;
    }

    string role = chooseUserRoleForManage();
    if (role.empty()) {
        cout << "添加失败：角色选择无效。" << endl;
        return;
    }

    string password;
    cout << "请输入密码（至少 6 位，不能全是空格）：";
    getline(cin, password);
    if (!isValidPassword(password)) {
        cout << "添加失败：密码至少 6 位，不能全是空格，不能包含 | 符号。" << endl;
        return;
    }

    string phone;
    cout << "请输入联系电话（11 位数字，以 1 开头）：";
    getline(cin, phone);
    phone = trim(phone);
    if (!isValidPhone(phone)) {
        cout << "添加失败：联系电话格式错误。" << endl;
        return;
    }

    User newUser;
    newUser.username = username;
    newUser.password = password;
    newUser.role = role;
    newUser.status = "正常";
    newUser.phone = phone;

    users.push_back(newUser);
    if (!saveUsers(users)) {
        users.pop_back();
        cout << "添加失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "添加用户成功。" << endl;
    writeLog(currentUser, "添加用户", "用户名：" + newUser.username + "，角色：" + newUser.role);
}

void disableUser(vector<User>& users, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以禁用用户。" << endl;
        return;
    }

    cout << "\n========== 禁用用户 ==========" << endl;
    string username;
    cout << "请输入要禁用的用户名（输入 0 取消）：";
    getline(cin, username);
    username = trim(username);
    if (username == "0") {
        cout << "已取消禁用用户。" << endl;
        return;
    }
    if (username == "admin") {
        cout << "禁用失败：不能禁用管理员 admin。" << endl;
        return;
    }

    User* user = findUser(users, username);
    if (user == NULL) {
        cout << "禁用失败：用户不存在。" << endl;
        return;
    }
    if (user->status == "禁用") {
        cout << "该用户已经是禁用状态。" << endl;
        return;
    }

    string oldStatus = user->status;
    user->status = "禁用";
    if (!saveUsers(users)) {
        user->status = oldStatus;
        cout << "禁用失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "禁用成功。" << endl;
    writeLog(currentUser, "禁用用户", "用户名：" + user->username);
}

void changeUserRole(vector<User>& users, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以修改用户角色。" << endl;
        return;
    }

    cout << "\n========== 修改用户角色 ==========" << endl;
    string username;
    cout << "请输入要修改角色的用户名（输入 0 取消）：";
    getline(cin, username);
    username = trim(username);
    if (username == "0") {
        cout << "已取消修改角色。" << endl;
        return;
    }
    if (username == "admin") {
        cout << "修改失败：不能修改管理员 admin 的角色。" << endl;
        return;
    }

    User* user = findUser(users, username);
    if (user == NULL) {
        cout << "修改失败：用户不存在。" << endl;
        return;
    }

    cout << "当前角色：" << user->role << endl;
    string newRole = chooseUserRoleForManage();
    if (newRole.empty()) {
        cout << "修改失败：角色选择无效。" << endl;
        return;
    }

    string oldRole = user->role;
    user->role = newRole;
    if (!saveUsers(users)) {
        user->role = oldRole;
        cout << "修改失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "角色修改成功。" << endl;
    writeLog(currentUser, "修改用户角色", "用户名：" + user->username + "，新角色：" + newRole);
}

void resetUserPassword(vector<User>& users, const User& currentUser) {
    if (!isAdmin(currentUser)) {
        cout << "权限不足：只有管理员可以重置密码。" << endl;
        return;
    }

    cout << "\n========== 重置用户密码 ==========" << endl;
    string username;
    cout << "请输入要重置密码的用户名（输入 0 取消）：";
    getline(cin, username);
    username = trim(username);
    if (username == "0") {
        cout << "已取消重置密码。" << endl;
        return;
    }

    User* user = findUser(users, username);
    if (user == NULL) {
        cout << "重置失败：用户不存在。" << endl;
        return;
    }

    string oldPassword = user->password;
    user->password = "123456";
    if (!saveUsers(users)) {
        user->password = oldPassword;
        cout << "重置失败：users.txt 保存失败。" << endl;
        return;
    }

    cout << "重置成功，密码已重置为 123456。" << endl;
    writeLog(currentUser, "重置密码", "用户名：" + user->username);
}

void auditReservation(vector<Device>& devices, vector<Reservation>& reservations, const vector<User>& users, const User& currentUser) {
    if (!isTeacher(currentUser) && !isAdmin(currentUser)) {
        cout << "权限不足：只有教师和管理员可以审核预约。" << endl;
        return;
    }

    vector<Reservation> pendingReservations;
    for (size_t i = 0; i < reservations.size(); i++) {
        if (reservations[i].status == "待审核" && getUserRole(users, reservations[i].username) == "学生") {
            pendingReservations.push_back(reservations[i]);
        }
    }
    quickSortReservations(pendingReservations);

    cout << "\n========== 审核预约 ==========" << endl;
    if (pendingReservations.empty()) {
        cout << "暂无待审核的学生预约。" << endl;
        return;
    }

    for (size_t i = 0; i < pendingReservations.size(); i++) {
        const Reservation& r = pendingReservations[i];
        cout << "预约编号：" << r.id
             << " | 设备编号：" << r.deviceId
             << " | 学生：" << r.username
             << " | 时间：" << r.startTime << " 至 " << r.endTime << endl;
        cout << "用途：" << r.purpose << " | 联系电话：" << r.phone << endl;
        cout << "----------------------------------------" << endl;
    }

    string reservationId;
    cout << "请输入要审核的预约编号（输入 0 取消）：";
    getline(cin, reservationId);
    reservationId = trim(reservationId);
    if (reservationId == "0") {
        cout << "已取消审核操作。" << endl;
        return;
    }

    Reservation* reservation = findReservation(reservations, reservationId);
    if (reservation == NULL) {
        cout << "审核失败：预约编号不存在。" << endl;
        return;
    }
    if (reservation->status != "待审核") {
        cout << "审核失败：只有“待审核”的预约可以审核。" << endl;
        return;
    }
    if (getUserRole(users, reservation->username) != "学生") {
        cout << "审核失败：本阶段只审核学生提交的预约。" << endl;
        return;
    }

    cout << "请选择审核结果：1. 通过  2. 拒绝：";
    string choice;
    getline(cin, choice);
    choice = trim(choice);

    if (choice == "1") {
        Device* device = findDevice(devices, reservation->deviceId);
        if (device == NULL) {
            cout << "审核失败：预约对应的设备不存在。" << endl;
            return;
        }
        if (device->status == "维护中" || device->status == "故障") {
            cout << "审核失败：设备当前状态为“" << device->status << "”，不能通过预约。" << endl;
            return;
        }
        if (hasTimeConflictExcept(reservations, reservation->deviceId, reservation->startTime, reservation->endTime, reservation->id)) {
            cout << "审核失败：该时间段与其他待审核或已通过预约冲突。" << endl;
            return;
        }

        string oldReservationStatus = reservation->status;
        string oldDeviceStatus = device->status;
        reservation->status = "已通过";
        device->status = "已预约";

        if (!saveDevices(devices)) {
            reservation->status = oldReservationStatus;
            device->status = oldDeviceStatus;
            cout << "审核失败：devices.txt 保存失败。" << endl;
            return;
        }
        if (!saveReservations(reservations)) {
            reservation->status = oldReservationStatus;
            device->status = oldDeviceStatus;
            saveDevices(devices);
            cout << "审核失败：reservations.txt 保存失败。" << endl;
            return;
        }

        cout << "审核完成：预约已通过，设备状态已更新为“已预约”。" << endl;
        writeLog(currentUser, "审核预约", "预约编号：" + reservation->id + "，结果：已通过");
    } else if (choice == "2") {
        string oldReservationStatus = reservation->status;
        reservation->status = "已拒绝";
        if (!saveReservations(reservations)) {
            reservation->status = oldReservationStatus;
            cout << "审核失败：reservations.txt 保存失败。" << endl;
            return;
        }
        cout << "审核完成：预约已拒绝。" << endl;
        writeLog(currentUser, "审核预约", "预约编号：" + reservation->id + "，结果：已拒绝");
    } else {
        cout << "输入无效，审核操作已取消。" << endl;
    }
}

void cancelReservation(vector<Reservation>& reservations, const User& currentUser) {
    vector<Reservation> cancelableReservations;
    for (size_t i = 0; i < reservations.size(); i++) {
        bool hasPermission = isAdmin(currentUser) || reservations[i].username == currentUser.username;
        bool canCancelStatus = reservations[i].status == "待审核" || reservations[i].status == "已通过";
        if (hasPermission && canCancelStatus) {
            cancelableReservations.push_back(reservations[i]);
        }
    }
    quickSortReservations(cancelableReservations);

    cout << "\n========== 取消预约 ==========" << endl;
    if (cancelableReservations.empty()) {
        cout << "暂无可以取消的预约。" << endl;
        return;
    }

    for (size_t i = 0; i < cancelableReservations.size(); i++) {
        const Reservation& r = cancelableReservations[i];
        cout << "预约编号：" << r.id
             << " | 设备编号：" << r.deviceId
             << " | 预约人：" << r.username
             << " | 时间：" << r.startTime << " 至 " << r.endTime
             << " | 状态：" << r.status << endl;
    }

    string reservationId;
    cout << "请输入要取消的预约编号（输入 0 取消）：";
    getline(cin, reservationId);
    reservationId = trim(reservationId);
    if (reservationId == "0") {
        cout << "已取消操作。" << endl;
        return;
    }

    Reservation* reservation = findReservation(reservations, reservationId);
    if (reservation == NULL) {
        cout << "取消失败：预约编号不存在。" << endl;
        return;
    }
    if (!isAdmin(currentUser) && reservation->username != currentUser.username) {
        cout << "取消失败：只能取消自己的预约。" << endl;
        return;
    }
    if (reservation->status != "待审核" && reservation->status != "已通过") {
        cout << "取消失败：只有“待审核”或“已通过”的预约可以取消。" << endl;
        return;
    }

    string oldStatus = reservation->status;
    reservation->status = "已取消";
    if (!saveReservations(reservations)) {
        reservation->status = oldStatus;
        cout << "取消失败：reservations.txt 保存失败。" << endl;
        return;
    }

    cout << "取消成功：预约状态已改为“已取消”。设备状态本阶段不自动修改。" << endl;
    writeLog(currentUser, "取消预约", "预约编号：" + reservation->id + "，设备编号：" + reservation->deviceId);
}

void finishReservation(vector<Device>& devices, vector<Reservation>& reservations, vector<UsageRecord>& usageRecords, const User& currentUser) {
    if (!isTeacher(currentUser) && !isAdmin(currentUser)) {
        cout << "权限不足：只有教师和管理员可以确认预约完成。" << endl;
        return;
    }

    vector<Reservation> approvedReservations;
    for (size_t i = 0; i < reservations.size(); i++) {
        if (reservations[i].status == "已通过") {
            approvedReservations.push_back(reservations[i]);
        }
    }
    quickSortReservations(approvedReservations);

    cout << "\n========== 确认预约完成 ==========" << endl;
    if (approvedReservations.empty()) {
        cout << "暂无可以确认完成的预约。" << endl;
        return;
    }

    for (size_t i = 0; i < approvedReservations.size(); i++) {
        const Reservation& r = approvedReservations[i];
        cout << "预约编号：" << r.id
             << " | 设备编号：" << r.deviceId
             << " | 预约人：" << r.username
             << " | 时间：" << r.startTime << " 至 " << r.endTime << endl;
    }

    string reservationId;
    cout << "请输入要确认完成的预约编号（输入 0 取消）：";
    getline(cin, reservationId);
    reservationId = trim(reservationId);
    if (reservationId == "0") {
        cout << "已取消确认完成操作。" << endl;
        return;
    }

    Reservation* reservation = findReservation(reservations, reservationId);
    if (reservation == NULL) {
        cout << "确认失败：预约编号不存在。" << endl;
        return;
    }
    if (reservation->status != "已通过") {
        cout << "确认失败：只有“已通过”的预约可以确认完成。" << endl;
        return;
    }

    Device* device = findDevice(devices, reservation->deviceId);
    if (device == NULL) {
        cout << "确认失败：预约对应的设备不存在。" << endl;
        return;
    }

    string description;
    cout << "请输入使用说明（可直接回车使用默认说明）：";
    getline(cin, description);
    description = trim(description);
    if (description.empty()) {
        description = "正常完成";
    }
    if (containsSeparator(description)) {
        cout << "确认失败：使用说明不能包含 | 符号。" << endl;
        return;
    }

    UsageRecord newRecord;
    newRecord.id = makeUsageId(usageRecords);
    newRecord.reservationId = reservation->id;
    newRecord.deviceId = reservation->deviceId;
    newRecord.deviceName = device->name;
    newRecord.username = reservation->username;
    newRecord.actualStart = reservation->startTime;
    newRecord.actualEnd = reservation->endTime;
    newRecord.confirmer = currentUser.username;
    newRecord.description = description;

    string oldReservationStatus = reservation->status;
    string oldDeviceStatus = device->status;
    reservation->status = "已完成";
    if (device->status != "故障" && device->status != "维护中") {
        device->status = "空闲";
    }
    usageRecords.push_back(newRecord);

    if (!saveReservations(reservations)) {
        usageRecords.pop_back();
        reservation->status = oldReservationStatus;
        device->status = oldDeviceStatus;
        cout << "确认失败：reservations.txt 保存失败。" << endl;
        return;
    }
    if (!saveDevices(devices)) {
        usageRecords.pop_back();
        reservation->status = oldReservationStatus;
        device->status = oldDeviceStatus;
        saveReservations(reservations);
        cout << "确认失败：devices.txt 保存失败。" << endl;
        return;
    }
    if (!saveUsageRecords(usageRecords)) {
        usageRecords.pop_back();
        reservation->status = oldReservationStatus;
        device->status = oldDeviceStatus;
        saveReservations(reservations);
        saveDevices(devices);
        cout << "确认失败：usage.txt 保存失败。" << endl;
        return;
    }

    cout << "确认完成成功：预约已完成，使用记录已生成，记录编号：" << newRecord.id << endl;
    if (oldDeviceStatus != "故障" && oldDeviceStatus != "维护中") {
        cout << "设备状态已自动更新为“空闲”。" << endl;
    } else {
        cout << "设备原状态为“" << oldDeviceStatus << "”，本次不自动改为空闲。" << endl;
    }
    writeLog(currentUser, "确认完成", "预约编号：" + reservation->id + "，使用记录编号：" + newRecord.id);
}

bool login(const vector<User>& users, User& currentUser) {
    cout << "\n========== 用户登录 ==========" << endl;

    for (int attempt = 1; attempt <= 3; attempt++) {
        string username;
        string password;

        cout << "用户名：";
        getline(cin, username);
        username = trim(username);

        cout << "密码：";
        getline(cin, password);

        bool success = false;
        for (size_t i = 0; i < users.size(); i++) {
            if (users[i].username == username && users[i].password == password) {
                if (users[i].status == "禁用") {
                    cout << "登录失败：该用户已被禁用。" << endl;
                    success = false;
                } else {
                    currentUser = users[i];
                    cout << "登录成功，当前用户：" << currentUser.username
                         << "，角色：" << currentUser.role << endl;
                    writeLog(currentUser, "登录系统", "登录成功");
                    return true;
                }
                break;
            }
        }

        if (!success) {
            cout << "登录失败，还剩 " << (3 - attempt) << " 次机会。" << endl;
        }
    }

    cout << "登录失败 3 次，返回登录首页。" << endl;
    return false;
}

void userMenu(vector<User>& users, vector<Device>& devices, vector<Reservation>& reservations, vector<UsageRecord>& usageRecords, vector<Repair>& repairs, vector<Material>& materials, User currentUser) {
    while (true) {
        cout << "\n========== 实验室设备管理系统（控制台核心版） ==========" << endl;
        cout << "当前用户：" << currentUser.username << " | 角色：" << currentUser.role << endl;

        if (isStudent(currentUser)) {
            cout << "1. 查看设备列表" << endl;
            cout << "2. 查询设备" << endl;
            cout << "3. 查看我的预约" << endl;
            cout << "4. 新增预约" << endl;
            cout << "5. 取消我的预约" << endl;
            cout << "6. 查看我的使用记录" << endl;
            cout << "7. 提交故障报修" << endl;
            cout << "8. 查看我的报修" << endl;
            cout << "9. 修改我的密码" << endl;
            cout << "0. 退出登录" << endl;
        } else if (isTeacher(currentUser)) {
            cout << "1. 查看设备列表" << endl;
            cout << "2. 查询设备" << endl;
            cout << "3. 修改设备状态" << endl;
            cout << "4. 查看预约列表" << endl;
            cout << "5. 新增预约" << endl;
            cout << "6. 审核学生预约" << endl;
            cout << "7. 取消预约" << endl;
            cout << "8. 确认预约完成" << endl;
            cout << "9. 查看使用记录" << endl;
            cout << "10. 查看报修记录" << endl;
            cout << "11. 查看耗材库存" << endl;
            cout << "12. 查看统计报表" << endl;
            cout << "13. 修改我的密码" << endl;
            cout << "0. 退出登录" << endl;
        } else {
            cout << "1. 查看设备列表" << endl;
            cout << "2. 查询设备" << endl;
            cout << "3. 添加设备" << endl;
            cout << "4. 修改设备信息" << endl;
            cout << "5. 删除设备" << endl;
            cout << "6. 修改设备状态" << endl;
            cout << "7. 查看预约列表" << endl;
            cout << "8. 新增预约" << endl;
            cout << "9. 审核学生预约" << endl;
            cout << "10. 取消预约" << endl;
            cout << "11. 确认预约完成" << endl;
            cout << "12. 查看使用记录" << endl;
            cout << "13. 查看报修记录" << endl;
            cout << "14. 处理报修" << endl;
            cout << "15. 查看耗材库存" << endl;
            cout << "16. 添加耗材" << endl;
            cout << "17. 修改耗材" << endl;
            cout << "18. 查看统计报表" << endl;
            cout << "19. 导出统计报表" << endl;
            cout << "20. 查看操作日志" << endl;
            cout << "21. 查看用户列表" << endl;
            cout << "22. 添加用户" << endl;
            cout << "23. 禁用用户" << endl;
            cout << "24. 修改用户角色" << endl;
            cout << "25. 重置用户密码" << endl;
            cout << "26. 修改我的密码" << endl;
            cout << "27. 数据备份" << endl;
            cout << "0. 退出登录" << endl;
        }
        cout << "请选择：";

        string choice;
        getline(cin, choice);
        choice = trim(choice);

        if (isStudent(currentUser)) {
            if (choice == "1") {
                showDevices(devices);
            } else if (choice == "2") {
                queryDevices(devices);
            } else if (choice == "3") {
                showReservations(reservations, currentUser);
            } else if (choice == "4") {
                addReservation(devices, reservations, currentUser);
            } else if (choice == "5") {
                cancelReservation(reservations, currentUser);
            } else if (choice == "6") {
                showUsageRecords(usageRecords, currentUser);
            } else if (choice == "7") {
                submitRepair(devices, repairs, currentUser);
            } else if (choice == "8") {
                showRepairs(repairs, currentUser);
            } else if (choice == "9") {
                changeOwnPassword(users, currentUser);
            } else if (choice == "0") {
                cout << "已退出登录。" << endl;
                break;
            } else {
                cout << "输入无效，请重新选择。" << endl;
            }
        } else if (isTeacher(currentUser)) {
            if (choice == "1") {
                showDevices(devices);
            } else if (choice == "2") {
                queryDevices(devices);
            } else if (choice == "3") {
                changeDeviceStatus(devices, currentUser);
            } else if (choice == "4") {
                showReservations(reservations, currentUser);
            } else if (choice == "5") {
                addReservation(devices, reservations, currentUser);
            } else if (choice == "6") {
                auditReservation(devices, reservations, users, currentUser);
            } else if (choice == "7") {
                cancelReservation(reservations, currentUser);
            } else if (choice == "8") {
                finishReservation(devices, reservations, usageRecords, currentUser);
            } else if (choice == "9") {
                showUsageRecords(usageRecords, currentUser);
            } else if (choice == "10") {
                showRepairs(repairs, currentUser);
            } else if (choice == "11") {
                showMaterials(materials, currentUser);
            } else if (choice == "12") {
                showStatisticsReport(devices, reservations, usageRecords, currentUser);
            } else if (choice == "13") {
                changeOwnPassword(users, currentUser);
            } else if (choice == "0") {
                cout << "已退出登录。" << endl;
                break;
            } else {
                cout << "输入无效，请重新选择。" << endl;
            }
        } else {
            if (choice == "1") {
                showDevices(devices);
            } else if (choice == "2") {
                queryDevices(devices);
            } else if (choice == "3") {
                addDevice(devices, currentUser);
            } else if (choice == "4") {
                modifyDevice(devices, currentUser);
            } else if (choice == "5") {
                deleteDevice(devices, reservations, currentUser);
            } else if (choice == "6") {
                changeDeviceStatus(devices, currentUser);
            } else if (choice == "7") {
                showReservations(reservations, currentUser);
            } else if (choice == "8") {
                addReservation(devices, reservations, currentUser);
            } else if (choice == "9") {
                auditReservation(devices, reservations, users, currentUser);
            } else if (choice == "10") {
                cancelReservation(reservations, currentUser);
            } else if (choice == "11") {
                finishReservation(devices, reservations, usageRecords, currentUser);
            } else if (choice == "12") {
                showUsageRecords(usageRecords, currentUser);
            } else if (choice == "13") {
                showRepairs(repairs, currentUser);
            } else if (choice == "14") {
                processRepair(devices, repairs, currentUser);
            } else if (choice == "15") {
                showMaterials(materials, currentUser);
            } else if (choice == "16") {
                addMaterial(materials, currentUser);
            } else if (choice == "17") {
                modifyMaterial(materials, currentUser);
            } else if (choice == "18") {
                showStatisticsReport(devices, reservations, usageRecords, currentUser);
            } else if (choice == "19") {
                exportStatisticsReport(devices, reservations, usageRecords, currentUser);
            } else if (choice == "20") {
                showLogs(currentUser);
            } else if (choice == "21") {
                showUsers(users, currentUser);
            } else if (choice == "22") {
                adminAddUser(users, currentUser);
            } else if (choice == "23") {
                disableUser(users, currentUser);
            } else if (choice == "24") {
                changeUserRole(users, currentUser);
            } else if (choice == "25") {
                resetUserPassword(users, currentUser);
            } else if (choice == "26") {
                changeOwnPassword(users, currentUser);
            } else if (choice == "27") {
                backupDataFiles(currentUser);
            } else if (choice == "0") {
                cout << "已退出登录。" << endl;
                break;
            } else {
                cout << "输入无效，请重新选择。" << endl;
            }
        }
    }
}

int main() {
    setupConsoleEncoding();

    vector<User> users = loadUsers();
    vector<Device> devices = loadDevices();
    vector<Reservation> reservations = loadReservations();
    vector<UsageRecord> usageRecords = loadUsageRecords();
    vector<Repair> repairs = loadRepairs();
    vector<Material> materials = loadMaterials();
    loadLogs();

    while (true) {
        cout << "\n========== 登录首页 ==========" << endl;
        cout << "1. 登录" << endl;
        cout << "2. 注册学生账号" << endl;
        cout << "3. 忘记密码" << endl;
        cout << "4. 算法说明与演示" << endl;
        cout << "0. 退出系统" << endl;
        cout << "请选择：";

        string choice;
        getline(cin, choice);
        choice = trim(choice);

        if (choice == "1") {
            User currentUser;
            if (login(users, currentUser)) {
                userMenu(users, devices, reservations, usageRecords, repairs, materials, currentUser);
            }
        } else if (choice == "2") {
            registerUser(users);
        } else if (choice == "3") {
            cout << "忘记密码请联系管理员重置密码。" << endl;
        } else if (choice == "4") {
            showAlgorithmMenu(devices, reservations);
        } else if (choice == "0") {
            cout << "系统已退出。" << endl;
            break;
        } else {
            cout << "输入无效，请重新选择。" << endl;
        }
    }

    return 0;
}
