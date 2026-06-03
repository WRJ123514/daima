#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// 传感器状态（可同时存在多种异常）
enum class AlertType { None, HighTemp, LowHumidity, LowLight };

class SensorSimulator {
public:
	static constexpr double kTempThreshold = 30.0;
	static constexpr double kHumiThreshold = 40.0;
	static constexpr int kLightThreshold = 200;

	SensorSimulator() {
		temperature = 0.0;
		humidity = 0.0;
		light = 0;
	}

	void generateData() {
		// 温度 15.0 ~ 45.0，湿度 20 ~ 90，光照 0 ~ 1000
		temperature = 15.0 + (rand() % 300) / 10.0;
		humidity = 20.0 + (rand() % 71);
		light = rand() % 1001;
		checkStatus();
	}

	void printData(int round) const {
		cout << fixed << setprecision(1);
		cout << "--- 第 " << round << " 次采样 ---\n";
		cout << "  温度: " << temperature << " °C\n";
		cout << "  湿度: " << humidity << " %\n";
		cout << "  光照: " << light << " Lux\n";
		writeStatus(cout);
	}

	void saveToFile(ostream& out, int round) const {
		out << fixed << setprecision(1);
		out << "--- 第 " << round << " 次采样 ---\n";
		out << "  温度: " << temperature << " °C\n";
		out << "  湿度: " << humidity << " %\n";
		out << "  光照: " << light << " Lux\n";
		writeStatus(out);
	}

	bool hasAlert() const { return !alerts_.empty(); }

private:
	double temperature = 0.0;
	double humidity = 0.0;
	int light = 0;
	vector<string> alerts_;

	static string alertMessage(AlertType type, double temp, double humi, int lux) {
		switch (type) {
			case AlertType::HighTemp: {
				ostringstream oss;
				oss << fixed << setprecision(1);
				oss << "【温度过高】当前 " << temp << " °C，超过上限 " << kTempThreshold << " °C";
				return oss.str();
			}
			case AlertType::LowHumidity: {
				ostringstream oss;
				oss << fixed << setprecision(1);
				oss << "【湿度过低】当前 " << humi << " %，低于下限 " << kHumiThreshold << " %";
				return oss.str();
			}
			case AlertType::LowLight:
				return "【光照不足】当前 " + to_string(lux) + " Lux，低于下限 " +
				       to_string(kLightThreshold) + " Lux";
			default:
				return "";
		}
	}

	void checkStatus() {
		alerts_.clear();

		if (temperature > kTempThreshold) {
			alerts_.push_back(alertMessage(AlertType::HighTemp, temperature, humidity, light));
		}
		if (humidity < kHumiThreshold) {
			alerts_.push_back(alertMessage(AlertType::LowHumidity, temperature, humidity, light));
		}
		if (light < kLightThreshold) {
			alerts_.push_back(alertMessage(AlertType::LowLight, temperature, humidity, light));
		}
	}

	void writeStatus(ostream& out) const {
		if (alerts_.empty()) {
			out << "  状态: 正常\n\n";
			return;
		}
		out << "  状态: 异常\n";
		for (const auto& msg : alerts_) {
			out << "  " << msg << '\n';
		}
		out << '\n';
	}
};

static void writeFileHeader(ostream& out) {
	out << "传感器环境监测记录\n";
	const time_t now = time(nullptr);
	out << "生成时间: " << ctime(&now);
	out << "异常阈值: 温度 > " << SensorSimulator::kTempThreshold << " °C | "
	    << "湿度 < " << SensorSimulator::kHumiThreshold << " % | "
	    << "光照 < " << SensorSimulator::kLightThreshold << " Lux\n";
	out << "========================================\n\n";
}

int main() {
	// 每次运行用新种子，保证重新生成随机数据
	srand(static_cast<unsigned>(time(nullptr)));

	const string fileName = "sensor_data.txt";
	// 每次运行覆盖旧文件，写入本轮全新记录
	ofstream log(fileName, ios::trunc);
	if (!log.is_open()) {
		cerr << "警告: 无法打开 " << fileName << "，仅输出到屏幕。\n\n";
	} else {
		writeFileHeader(log);
	}

	SensorSimulator mySensor;
	const int kSamples = 10;
	int alertCount = 0;

	cout << "开始模拟传感器数据（共 " << kSamples << " 次）...\n";
	cout << "记录文件: " << fileName << "（每次运行覆盖写入新数据）\n\n";

	for (int i = 1; i <= kSamples; ++i) {
		mySensor.generateData();
		mySensor.printData(i);

		if (log.is_open()) {
			mySensor.saveToFile(log, i);
			log.flush();
		}

		if (mySensor.hasAlert()) {
			++alertCount;
		}
	}

	const string summary =
	    "模拟结束，共 " + to_string(kSamples) + " 次采样，检出异常 " +
	    to_string(alertCount) + " 次。\n";

	cout << summary;
	if (log.is_open()) {
		log << summary;
	}

	cout << "数据已保存至 " << fileName << endl;
	return 0;
}
