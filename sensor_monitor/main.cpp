#include <fstream>
#include <iostream>
#include <iomanip>
#include <random>
#include <sstream>
#include <string>
#include <vector>

constexpr const char* kLogFile = "sensor_log.txt";

struct SensorData {
	double temperature;  // 摄氏度
	double humidity;     // 相对湿度 %
	double light;        // 光照强度 lux
};

// 正常范围参考（用于随机模拟）
constexpr double TEMP_MIN = 18.0;
constexpr double TEMP_MAX = 32.0;
constexpr double HUMIDITY_MIN = 40.0;
constexpr double HUMIDITY_MAX = 80.0;
constexpr double LIGHT_MIN = 300.0;
constexpr double LIGHT_MAX = 800.0;

// 异常判定阈值
constexpr double TEMP_HIGH_LIMIT = 35.0;
constexpr double HUMIDITY_LOW_LIMIT = 30.0;
constexpr double LIGHT_LOW_LIMIT = 200.0;

std::mt19937& rng() {
	static std::mt19937 gen{std::random_device{}()};
	return gen;
}

double randomInRange(double low, double high) {
	std::uniform_real_distribution<double> dist(low, high);
	return dist(rng());
}

// 模拟一次传感器读数；injectAnomaly 为 true 时随机注入一种异常
SensorData readSensors(bool injectAnomaly) {
	SensorData data{
		randomInRange(TEMP_MIN, TEMP_MAX),
		randomInRange(HUMIDITY_MIN, HUMIDITY_MAX),
		randomInRange(LIGHT_MIN, LIGHT_MAX),
	};

	if (!injectAnomaly) {
		return data;
	}

	std::uniform_int_distribution<int> pick(0, 2);
	switch (pick(rng())) {
		case 0:
			data.temperature = randomInRange(TEMP_HIGH_LIMIT + 1.0, 42.0);
			break;
		case 1:
			data.humidity = randomInRange(10.0, HUMIDITY_LOW_LIMIT - 0.1);
			break;
		default:
			data.light = randomInRange(50.0, LIGHT_LOW_LIMIT - 1.0);
			break;
	}
	return data;
}

std::string formatValue(double value) {
	std::ostringstream oss;
	oss << std::fixed << std::setprecision(1) << value;
	return oss.str();
}

std::vector<std::string> detectAnomalies(const SensorData& data) {
	std::vector<std::string> alerts;

	if (data.temperature > TEMP_HIGH_LIMIT) {
		alerts.push_back("【温度过高】当前 " + formatValue(data.temperature) +
		                 " °C，超过上限 " + formatValue(TEMP_HIGH_LIMIT) + " °C");
	}
	if (data.humidity < HUMIDITY_LOW_LIMIT) {
		alerts.push_back("【湿度过低】当前 " + formatValue(data.humidity) +
		                 " %，低于下限 " + formatValue(HUMIDITY_LOW_LIMIT) + " %");
	}
	if (data.light < LIGHT_LOW_LIMIT) {
		alerts.push_back("【光照不足】当前 " + formatValue(data.light) +
		                 " lux，低于下限 " + formatValue(LIGHT_LOW_LIMIT) + " lux");
	}

	return alerts;
}

void writeReading(std::ostream& out, int round, const SensorData& data) {
	out << std::fixed << std::setprecision(1);
	out << "--- 第 " << round << " 次采样 ---\n"
	    << "  温度: " << data.temperature << " °C\n"
	    << "  湿度: " << data.humidity << " %\n"
	    << "  光照: " << data.light << " lux\n";
}

void writeStatus(std::ostream& out, const std::vector<std::string>& alerts) {
	if (alerts.empty()) {
		out << "  状态: 正常\n\n";
		return;
	}
	out << "  状态: 异常\n";
	for (const auto& msg : alerts) {
		out << "  " << msg << '\n';
	}
	out << '\n';
}

void runOneSample(int round, bool injectAnomaly, int& anomalyCount, std::ofstream& log) {
	const SensorData data = readSensors(injectAnomaly);
	const auto alerts = detectAnomalies(data);

	writeReading(std::cout, round, data);
	writeStatus(std::cout, alerts);

	if (log.is_open()) {
		writeReading(log, round, data);
		writeStatus(log, alerts);
		log.flush();
	}

	if (!alerts.empty()) {
		++anomalyCount;
	}
}

int main() {
	std::ofstream log(kLogFile, std::ios::app);
	if (!log.is_open()) {
		std::cerr << "警告: 无法打开 " << kLogFile << "，仅输出到屏幕。\n\n";
	} else {
		log << "\n========== 新会话 ==========\n";
		log.flush();
	}

	std::cout << "传感器环境监测模拟\n"
	          << "异常阈值: 温度 > " << TEMP_HIGH_LIMIT << " °C | "
	          << "湿度 < " << HUMIDITY_LOW_LIMIT << " % | "
	          << "光照 < " << LIGHT_LOW_LIMIT << " lux\n"
	          << "记录文件: " << kLogFile << "（追加写入）\n"
	          << "操作: 回车=再采样一次，b=连续采样10次，q=退出\n\n";

	int round = 0;
	int anomalyCount = 0;
	std::string input;

	while (true) {
		std::cout << "按回车生成新数据，或输入 b / q: ";
		if (!std::getline(std::cin, input)) {
			break;
		}

		if (input == "q" || input == "Q") {
			break;
		}

		if (input == "b" || input == "B") {
			constexpr int kBatch = 10;
			std::cout << "\n连续采样 " << kBatch << " 次:\n\n";
			for (int i = 0; i < kBatch; ++i) {
				++round;
				runOneSample(round, (round % 3 == 0), anomalyCount, log);
			}
			continue;
		}

		// 单次采样（回车或其它非 q/b 输入）
		++round;
		runOneSample(round, (round % 3 == 0), anomalyCount, log);
	}

	const std::string summary =
	    "模拟结束，共 " + std::to_string(round) + " 次采样，检出异常 " +
	    std::to_string(anomalyCount) + " 次。\n";
	std::cout << summary;
	if (log.is_open()) {
		log << summary;
	}

	return 0;
}
