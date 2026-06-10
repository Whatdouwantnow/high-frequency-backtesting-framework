//
//  backtest.h
//  BackTest
//
//  Created by 方宇哲 on 9/4/2024.
//

#ifndef backtest_h
#define backtest_h
#include <vector>
#include <string>
#include <map>
#include <unordered_map>

using namespace std;

// 结构体TradeData,用于保存一笔订单的数据
struct TradeData {
    string symbol;
    string ID;
    int date;
    int ls; // 0 is long, 1 is short
    long enter_time;
    double enter_price;
    int order_volume;
    int volume;
    long exit_time;
    double exit_price;
    float pnl;
    float HPT;
    float bps;
};

// 策略参数，包含开仓阈值和平仓阈值
struct Param{
    float open_long;
    float open_short;
    float close_long;
    float close_short;
};

// 搜参范围
struct ParamRange{
    vector<float> open_longs;
    vector<float> open_shorts;
    vector<float> close_longs;
    vector<float> close_shorts;
};

//记录一行原始数据
struct Row{
    int date;
    int time;
    string symbol;
    double askPx1;
    double askPx2;
    double askPx3;
    double bidPx1;
    double bidPx2;
    double bidPx3;
    int askVlm1;
    int askVlm2;
    int askVlm3;
    int bidVlm1;
    int bidVlm2;
    int bidVlm3;
    double lastPx;
    double score;
    double flag;
};

// 定义哈希函数的特化
namespace std {
    template<>
    struct hash<std::tuple<int, std::string>> {
        size_t operator()(const std::tuple<int, std::string>& t) const {
            // 使用组合哈希函数来计算哈希值
            size_t hashInt = std::hash<int>{}(std::get<0>(t));
            size_t hashString = std::hash<std::string>{}(std::get<1>(t));
            return hashInt ^ (hashString << 1);
        }
    };
}

// 手续费
struct Commission{
    int contract_multiplier; // 合约乘数
    int type; //0 for percent, 1 for fix
    float open; //开仓手续费
    float close; // 平仓手续费
};

// 结构体CurrentData, 用于保存基回测过程中的一些临时变量
struct CurrentData{
    vector<string> open_orders; // 当前的所有未平订单列表
    unordered_map<string, TradeData> order_info; // 当前的订单记录
    vector<string> logs; // 当前的日志记录
    Param param; // 当前的策略参数
    int current_date; // 当前交易日
    string current_symbol; // 当前合约名
    vector<Row> current_data; // 当前回测使用的原始数据
    int current_index; // 当前遍历到的索引
    int used_id = -1; // 使用过的订单id
    Commission current_commission; //当前手续费
    vector<string> id_list; //当前订单id列表
    int current_position; // 当前净持仓
};

// 暂存指标current_statistics,记录基回测的指标计算结果
struct current_statistics{
    float sum_pnl; // 总损益
    int volume; // 总手数
    float sum_bps; // bps之和
    int long_order_count; // 多头订单数
    int short_order_count; // 空头订单数
    int long_order_sum; // 多头订单损益之和
    int short_order_sum; // 空头订单损益之和
    float profit_sum; // 盈利总金额
    int profit_count;// 盈利单数
    float loss_sum;// 亏损总金额
    int loss_count;// 亏损单数
    int HPT_sum; // 持仓时间之和
    vector<float> accumulated_pnl; // 累积损益序列
};

// Metrics结构体，记录回测指标
struct Metrics{
    float total_pnl; //总损益
    float profit_to_loss_ratio; //盈亏比
    int number_of_orders; // 总订单数
    int total_volume; // 总手数
    float volumes_per_order; // 平均每笔订单发出的手数
    float win_rate; // 胜率
    float HPT; // 平均持仓时间
    float avg_pnl; // 每笔订单平均损益
    float avg_long_pnl; // 多头订单平均损益
    float avg_short_pnl; // 空头订单平均损益
    float avg_bps; // 平均费前bps
};

// Configs结构体,记录回测配置
struct Configs{
    unordered_map<string, Commission> commission; // 手续费
    bool if_broker; // 是否开启经济商模式,如果不开启,则会跳过broker函数，目前未开放此功能
};


class backtest{
private:
    unordered_map<tuple<int, string>, vector<Row>* > datas; // 存储数据，一个<日期，合约>组合映射一个数据指针
    map<tuple<int, string>, vector<TradeData>> total_orders; // 保存所有交易订单
    unordered_map<tuple<int, string>, vector<string>> total_logs; // 保存所有交易日志
    unordered_map<tuple<int, string>, current_statistics> total_metrics; // 保存所有回测指标
    vector<string> targets; // 保存所有合约
    vector<int> dates; // 保存所有交易日
    Configs config; // 保存回测配置
    map<string, long> running_times; // 保存各函数运行时间
    
public:
    backtest(const Configs& input): config(input){}
    ~backtest(){
        for (string symbol: targets){
            for (int date: dates){
                delete datas[{date, symbol}];
            }
        }
    }
    void load_data(const string& filename); // 加载数据
    vector<Row>* get_data(string symbol, int date); // load_data中的辅助函数，用于获取单日单合约数据指针
    void base_run(string symbol, int date, Param param); // 基回测，实现对单个合约和交易日在某个参数下的回测
    void run(vector<string> symbols, vector<int> dates, Param param);// 在指定合约列表和交易日区间内进行回测
    void next(vector<Row> & data, int index, CurrentData & cd); // 策略函数，用户可以编辑这个函数，实现对单个时间点的交易行为进行控制
    void buy(int volume, float price, CurrentData & cd); // 多头买入
    void sell(int volume, float price, CurrentData & cd); // 空头卖出
    void close(string order_id, float price, CurrentData & cd); // 对某笔订单平仓
    float pnl_calculator(float enter_price, float exit_price, int volume, int ls, CurrentData& cd);
    // 计算订单损益
    void get_order_info(vector<string> symbols, vector<int> dates, pair<int,int> show_range);
    // 获取订单记录
    string id_mapping(int ID); // 将整数的订单id转为string的标准格式id
    void check_data(string symbol, int date, pair<int,int> show_range); // 查看原始数据
    void print_row(const Row& row); // 打印一行原始数据
    void get_log(vector<string> symbols, vector<int> dates, pair<int,int> show_range); // 获取交易日志
    void get_targets(); // 获取数据内包含的所有合约
    void get_dates();   // 获取数据内包含的所有交易日
    void acc_run(vector<string> symbols, vector<int> dates, Param param); // 使用多线程加速运算的run函数
    Metrics eval(vector<string> symbols, vector<int> dates, bool print); // 生成指定合约列表和交易日区间内的回测指标
    void plot(vector<string> symbols, vector<int> dates); // 绘制指定合约列表和交易日区间内的回测图像
    void base_eval(vector<TradeData> vec, int date, string symbol); //对基回测的交易记录进行指标计算，计算结果存储在”暂存指标“(Current_Statistics)里，之后eval函数会对Current_Statistics进行计算，生成合总之后的指标
    void report_running_time(); // 报告各个函数的运行时间
    void base_plot(vector<float> accumulated_pnl); // 对一条累积损益序列进行图像绘制
    void opt_strategy(vector<string> symbols, vector<int> dates, ParamRange pr, vector<string> keys);
    
};

#endif /* backtest_h */



/**
 在量化交易中，研究者需要使用历史数据对策略进行回测,
 
 
 */
