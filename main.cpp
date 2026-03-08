#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>

// --- 문자열 치환 헬퍼 함수들 ---
void replaceAll(std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    size_t start_pos = 0;
    while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
        str.replace(start_pos, from.length(), to);
        start_pos += to.length();
    }
}

std::string escapeString(std::string text) {
    replaceAll(text, "|", "&#124;");
    return text;
}

std::string unescapeString(std::string text) {
    replaceAll(text, "&#124;", "|");
    return text;
}
// ----------------------------------------------

struct StudyRecord {
    std::string subject;
    std::string pages;
};

class ReviewManager {
private:
    std::map<int, StudyRecord> database;
    const std::vector<int> offsets = { 1, 3, 6, 13, 29 };
    const std::string filename = "study_data.txt";

public:
    ReviewManager() {
        loadData();
    }

    void loadData() {
        std::ifstream file(filename);
        if (!file.is_open()) return;

        std::string line;

        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string dayStr, subject, pages;

            if (std::getline(ss, dayStr, '|') &&
                std::getline(ss, subject, '|') &&
                std::getline(ss, pages)) {

                try {
                    int day = std::stoi(dayStr);
                    subject = unescapeString(subject);
                    pages = unescapeString(pages);

                    database[day] = { subject, pages };
                }
                catch (...) {
                    continue;
                }
            }
        }
        file.close();
    }

    void appendToFile(int day, std::string subject, std::string pages) {
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            std::string safeSubject = escapeString(subject);
            std::string safePages = escapeString(pages);
            file << day << "|" << safeSubject << "|" << safePages << "\n";
            file.close();
        }
        else {
            std::cout << "오류: 파일에 기록할 수 없습니다.\n";
        }
    }

    void viewAllRecords() {
        std::cout << "\n--- 전체 공부 기록 조회 ---\n";
        if (database.empty()) {
            std::cout << ">> 아직 저장된 기록이 없습니다.\n";
            return;
        }

        for (const auto& record : database) {
            std::cout << "[ " << record.first << "일차 ] "
                << record.second.subject << " / "
                << record.second.pages << "\n";
        }
        std::cout << "---------------------------\n";
        std::cout << "총 " << database.size() << "일치의 기록이 있습니다.\n";

        int lastDay = database.rbegin()->first;
        std::cout << ">> 마지막 기록은 " << lastDay << "일차 입니다.\n";
    }

    // [기능 수정] 0 입력 시 취소 기능 추가
    void addRecord() {
        int day;
        std::string subject;
        std::string pages;

        std::cout << "\n--- 공부 기록 입력 ---\n";

        if (!database.empty()) {
            int lastDay = database.rbegin()->first;
            std::cout << "(참고: 마지막 기록은 " << lastDay << "일차 였습니다. 오늘은 " << lastDay + 1 << "일차인가요?)\n";
        }

        // 안내 메시지에 '0 입력 시 취소' 내용 추가
        std::cout << "몇 일째 기록인가요? (0을 입력하면 취소): ";
        while (!(std::cin >> day)) {
            std::cout << "숫자만 입력해주세요: ";
            std::cin.clear();
            std::cin.ignore(1000, '\n');
        }
        std::cin.ignore();

        // [비상구] 0을 입력했는지 확인
        if (day == 0) {
            std::cout << ">> 입력을 취소하고 메인 메뉴로 돌아갑니다.\n";
            return; // 함수를 즉시 종료하여 메인 메뉴로 복귀
        }

        if (database.find(day) != database.end()) {
            std::cout << "주의: " << day << "일차 기록은 이미 존재합니다.\n";
            return;
        }

        std::cout << "공부한 과목: ";
        std::getline(std::cin, subject);

        std::cout << "공부한 분량 (페이지): ";
        std::getline(std::cin, pages);

        database[day] = { subject, pages };
        appendToFile(day, subject, pages);

        std::cout << ">> " << day << "일차 기록이 저장되었습니다.\n";
    }

    // [기능 수정] 0 입력 시 취소 기능 추가
    void checkReview() {
        int currentDay;
        std::cout << "\n--- 오늘의 복습 확인 ---\n";

        if (!database.empty()) {
            int lastDay = database.rbegin()->first;
            std::cout << "(참고: 마지막 공부 기록은 " << lastDay << "일차 입니다)\n";
        }

        std::cout << "오늘은 공부 시작한 지 며칠째인가요? (0을 입력하면 취소): ";
        while (!(std::cin >> currentDay)) {
            std::cout << "숫자만 입력해주세요: ";
            std::cin.clear();
            std::cin.ignore(1000, '\n');
        }

        // [비상구] 0을 입력했는지 확인
        if (currentDay == 0) {
            std::cout << ">> 조회를 취소하고 메인 메뉴로 돌아갑니다.\n";
            return;
        }

        std::cout << "\n[ " << currentDay << "일차 복습 리스트 ]\n";
        bool foundAny = false;

        for (int offset : offsets) {
            int targetDay = currentDay - offset;

            if (targetDay > 0) {
                auto it = database.find(targetDay);
                if (it != database.end()) {
                    std::cout << "--------------------------------\n";
                    std::cout << "복습 대상: " << targetDay << "일차 기록 (" << offset << "일 전)\n";
                    std::cout << "과목: " << it->second.subject << "\n";
                    std::cout << "분량: " << it->second.pages << "\n";
                    foundAny = true;
                }
            }
        }

        if (!foundAny) {
            std::cout << ">> 오늘 날짜 기준으로 복습할 과거 기록이 없습니다.\n";
        }
        std::cout << "--------------------------------\n";
    }
};

int main() {
    ReviewManager manager;
    int choice;

    while (true) {
        std::cout << "\n=== 복습 도우미 (취소 기능 추가됨) ===\n";
        std::cout << "1. 공부 기록 입력하기\n";
        std::cout << "2. 오늘 복습할 내용 확인하기\n";
        std::cout << "3. 전체 기록 조회하기\n";
        std::cout << "0. 종료\n";
        std::cout << "선택: ";

        if (!(std::cin >> choice)) {
            std::cout << "잘못된 입력입니다.\n";
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            continue;
        }

        if (choice == 0) break;
        else if (choice == 1) manager.addRecord();
        else if (choice == 2) manager.checkReview();
        else if (choice == 3) manager.viewAllRecords();
        else std::cout << "올바른 번호를 선택해주세요.\n";
    }

    return 0;
}