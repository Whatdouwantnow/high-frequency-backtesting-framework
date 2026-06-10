//
//  backtest.cpp
//  BackTest
//
//  Created by 方宇哲 on 9/4/2024.
//

#include <stdio.h>
#include "backtest.h"
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <thread>
#include <functional>
#include <chrono>


using namespace std;

void backtest::load_data(const string& filename){
    auto start = std::chrono::high_resolution_clock::now();
    ifstream file(filename);

    if (!file.is_open()) {
        cerr << "Failed to open file: " << filename << endl;
    }

    string line;
    bool flag = true;
    while (getline(file, line)) {
        if (flag){
            flag = false;
        } else{
            Row row;
            istringstream iss(line);
            string token;
            int count = 0;
            while (getline(iss, token, ',')) {
                switch (count) {
                    case 0:
                        row.date = stoi(token);
                        break;
                    case 1:
                        row.time = stoi(token);
                        break;
                    case 2:
                        row.symbol = token;
                        break;
                    case 3:
                        row.askPx1 = stod(token);
                        break;
                    case 4:
                        row.askPx2 = stod(token);
                        break;
                    case 5:
                        row.askPx3 = stod(token);
                        break;
                    case 6:
                        row.bidPx1 = stod(token);
                        break;
                    case 7:
                        row.bidPx2 = stod(token);
                        break;
                    case 8:
                        row.bidPx3 = stod(token);
                        break;
                    case 9:
                        row.askVlm1 = stoi(token);
                        break;
                    case 10:
                        row.askVlm2 = stoi(token);
                        break;
                    case 11:
                        row.askVlm3 = stoi(token);
                        break;
                    case 12:
                        row.bidVlm1 = stoi(token);
                        break;
                    case 13:
                        row.bidVlm2 = stoi(token);
                        break;
                    case 14:
                        row.bidVlm3 = stoi(token);
                        break;
                    case 15:
                        row.lastPx = stod(token);
                        break;
                    case 16:
                        row.score = stod(token);
                        break;
                    case 17:
                        row.flag = stoi(token);
                        break;
                    default:
                        std::cerr << "Error: too many fields" << std::endl;
                        break;
                    }
                    count++;
                }
            vector<Row>* data = get_data(row.symbol, row.date);
            //cout << "111" << endl;
            data->push_back(row);
            
        }
    }
    file.close();
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["load_data"] = duration.count();
}

vector<Row>* backtest::get_data(string symbol, int date){
    tuple<int, string> key = make_tuple(date, symbol);
    auto it = datas.find(key);
    if (it != datas.end()){
        return it->second;
    } else{
        auto t1 = find(targets.begin(), targets.end(), symbol);
        auto t2 = find(dates.begin(), dates.end(), date);
        if (t1 == targets.end())
            targets.push_back(symbol);
        if (t2 == dates.end())
            dates.push_back(date);
        datas[key] = new vector<Row>();
        return datas[key];
    }
}

string backtest::id_mapping(int ID){
    string id = to_string(ID);
    int zerosToAdd = static_cast<int>(8 - id.length());
    string result = id.insert(0, zerosToAdd, '0');
    return result;
}


bool compareByString(const TradeData& a, const TradeData& b) {
    return a.ID < b.ID;
}



void backtest::buy(int volume, float price, CurrentData & cd){
    //cout << " vol: "<< vol << " Comment: " << cd.comment << endl;
    cd.current_position += volume;
    cd.used_id++;
    string ID = id_mapping(cd.used_id);
    cd.id_list.push_back(ID);
    TradeData new_record = {cd.current_symbol, ID, cd.current_date, 0, cd.current_data[cd.current_index].time, price, volume, volume, -100, -100, -100, -100, -100};
    
    cd.order_info[ID] = new_record;
    cd.open_orders.push_back(ID);
    
    stringstream ss;
    ss << setw(6) << "Buy "
        << setw(10) << ID
        << setw(8) << cd.current_symbol
        << setw(10) << cd.current_data[cd.current_index].time
        << setw(8) << volume
        << setw(8) << price
        << setw(10) << cd.current_position << "   ";
    for (string id : cd.open_orders){
        ss << id << " ";
    }
    ss << endl;
    cd.logs.push_back(ss.str());
    
}

void backtest::sell(int volume, float price, CurrentData& cd){

    cd.current_position -= volume;
    cd.used_id++;
    string ID = id_mapping(cd.used_id);
    cd.id_list.push_back(ID);
    TradeData new_record = {cd.current_symbol, ID, cd.current_date, 1, cd.current_data[cd.current_index].time, price, volume, volume, -100, -100, -100, -100, -100};
    
    cd.order_info[ID] = new_record;
    cd.open_orders.push_back(ID);
    
    stringstream ss;
    ss << setw(6) << "Sell "
        << setw(10) << ID
        << setw(8) << cd.current_symbol
        << setw(10) << cd.current_data[cd.current_index].time
        << setw(8) << volume
        << setw(8) << price
        << setw(10) << cd.current_position << "   ";
    for (string id : cd.open_orders){
        ss << id << " ";
    }
    ss << endl;
    cd.logs.push_back(ss.str());
}


void backtest::close(string order_id, float price, CurrentData& cd){

    auto it = std::find(cd.open_orders.begin(), cd.open_orders.end(), order_id);
    int vol = cd.order_info[order_id].volume;

    if (it != cd.open_orders.end()) {
        cd.open_orders.erase(it);
    } else{
        //cout << "Didn't find the order to close!" << endl;
        stringstream ss;
        ss << setw(6) << "Close "
            << setw(10) << order_id
            << setw(8) << cd.current_symbol
            << setw(10) << cd.current_data[cd.current_index].time
            << setw(8) << "Fail"
            << setw(8) << "Fail"
            << setw(10) << cd.current_position << "   ";
        for (string id : cd.open_orders){
            ss << id << " ";
            if (id == ""){
                ss << "F";
            }
        }
        ss << endl;
        cd.logs.push_back(ss.str());
        return;
    }
    
    int& time = cd.current_data[cd.current_index].time;
    cd.order_info[order_id].exit_price = price;
    cd.order_info[order_id].exit_time = time;
    cd.order_info[order_id].pnl = pnl_calculator(cd.order_info[order_id].enter_price, price, cd.order_info[order_id].volume, cd.order_info[order_id].ls, cd);
    cd.order_info[order_id].HPT = (time - cd.order_info[order_id].enter_time)/1000;
    cd.order_info[order_id].bps = (cd.order_info[order_id].exit_price / cd.order_info[order_id].enter_price - 1) * 1e4 * pow(-1, cd.order_info[order_id].ls);
    cd.current_position -= vol * pow(-1, cd.order_info[order_id].ls);
    
    stringstream ss;
    ss << setw(6) << "Close "
        << setw(10) << order_id
        << setw(8) << cd.current_symbol
        << setw(10) << cd.current_data[cd.current_index].time
        << setw(8) << vol
        << setw(8) << price
        << setw(10) << cd.current_position << "   ";
    for (string id : cd.open_orders){
        ss << id << " ";
    }
    ss << endl;
    cd.logs.push_back(ss.str());
    
}


float backtest::pnl_calculator(float enter_price, float exit_price, int volume, int ls, CurrentData& cd){
    float commission;
    if (cd.current_commission.type == 0){
        commission = (enter_price * cd.current_commission.open + exit_price * cd.current_commission.close) * volume;
    } else{
        commission = (cd.current_commission.open + cd.current_commission.close) * volume;
    }
    float pnl = (exit_price - enter_price) * cd.current_commission.contract_multiplier * volume * pow(-1, ls) - commission;
    return pnl;
}


void backtest::base_run(string symbol, int date, Param param){
    CurrentData cd;
    vector<Row> data = *datas[{date, symbol}];
    cd.current_data = data;
    cd.current_date = date;
    cd.current_symbol = symbol;
    cd.used_id = -1;
    cd.current_commission = config.commission[symbol];
    cd.param = param;
    cd.current_position = 0;
    cd.open_orders.clear();
    for (int i = 0; i < data.size(); i++){
        cd.current_index = i;
        next(data, i, cd);
    }
    
    vector<string> temp_open_orders = cd.open_orders;
    
    if (temp_open_orders.size() > 0){
        for (string order_id: temp_open_orders){
        
            if (cd.order_info[order_id].ls == 0){
                close(order_id, data[data.size()-1].bidPx1, cd);
            } else {
                close(order_id, data[data.size()-1].askPx1, cd);
            }
        }
    }
    vector<TradeData> vec;
    sort(cd.id_list.begin(), cd.id_list.end(), [](const string& i, const string& j){return i < j;});
    for (string id: cd.id_list){
        vec.push_back(cd.order_info[id]);
    }
    total_orders[{date,symbol}] = vec;
    total_logs[{date,symbol}] = cd.logs;
    base_eval(vec,date,symbol); //调用base_eval，对当前基回测计算各项指标
};


void backtest::run(vector<string> symbols, vector<int> dates, Param param){
    auto start = std::chrono::high_resolution_clock::now();

    for (string symbol: symbols){
        for (int date: dates){
            base_run(symbol, date, param);
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["run"] = duration.count();
}

void backtest::acc_run(vector<string> symbols, vector<int> dates, Param param){
    auto start = std::chrono::high_resolution_clock::now();
    vector<thread> threads;
    for (string symbol: symbols){
        for (int date: dates){
            threads.emplace_back(bind(&backtest::base_run, this, symbol, date, param));
        }
    }
    for (auto& thread : threads) {
        thread.join();
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["acc_run"] = duration.count();
}


void backtest::print_row(const Row& row){
    std::cout << std::setw(10) << row.date << " "
              << std::setw(10) << row.time << " "
              << std::setw(10) << row.symbol << " "
              << std::setw(7) << row.askPx1 << " "
              << std::setw(7) << row.askPx2 << " "
              << std::setw(7) << row.askPx3 << " "
              << std::setw(7) << row.bidPx1 << " "
              << std::setw(7) << row.bidPx2 << " "
              << std::setw(7) << row.bidPx3 << " "
              << std::setw(7) << row.askVlm1 << " "
              << std::setw(7) << row.askVlm2 << " "
              << std::setw(7) << row.askVlm3 << " "
              << std::setw(7) << row.bidVlm1 << " "
              << std::setw(7) << row.bidVlm2 << " "
              << std::setw(7) << row.bidVlm3 << " "
              << std::setw(7) << row.lastPx << " "
              << std::setw(12) << row.score << " "
              << std::setw(7) << row.flag << std::endl;
}




void backtest::check_data(string symbol, int date, pair<int,int> show_range){
    cout << "Data Checking    "<< " Symbol: "<<symbol <<" "<<"Date: "<< date << endl;
    std::cout << std::setw(10) << "date" << " "
              << std::setw(10) << "time" << " "
              << std::setw(10) << "symbol" << " "
              << std::setw(7) << "askPx1" << " "
              << std::setw(7) << "askPx2" << " "
              << std::setw(7) << "askPx3" << " "
              << std::setw(7) << "bidPx1" << " "
              << std::setw(7) << "bidPx2" << " "
              << std::setw(7) << "bidPx3" << " "
              << std::setw(7) << "askVlm1" << " "
              << std::setw(7) << "askVlm2" << " "
              << std::setw(7) << "askVlm3" << " "
              << std::setw(7) << "bidVlm1" << " "
              << std::setw(7) << "bidVlm2" << " "
              << std::setw(7) << "bidVlm3" << " "
              << std::setw(7) << "lastPx" << " "
              << std::setw(12) << "score" << " "
              << std::setw(7) << "flag" << std::endl;
    
    vector<Row> temp = *datas[{date, symbol}];
    for (int i = show_range.first; i < show_range.second; i++){
        print_row(temp[i]);
    }
    cout << endl;
}


void backtest::report_running_time(){
    cout << "Running Time Report" << endl;
    for (string func_name:{"load_data","run","acc_run","get_order_info","eval","plot","opt_strategy"}){
        std::cout << "Time taken by "<<setw(15)<< func_name << ": " <<setw(10)<< running_times[func_name] << " microseconds" << std::endl;
    }
    cout << endl;
}

void backtest::get_order_info(vector<string> symbols, vector<int> dates, pair<int,int> show_range) {
    cout << "Orders: " << endl;
    auto start = std::chrono::high_resolution_clock::now();
    cout << setw(10) << "Date"
        << setw(10) << "Symbol"
        << setw(10) << "ID"
        << setw(12) << "Enter_Time"
        << setw(12) << "Enter_Price"
        << setw(14) << "Order_Volume"
        << setw(10) << "Volume"
        << setw(12) << "Exit_Time"
        << setw(12) << "Exit_Price"
        << setw(8)  << "LS"
        << setw(10) << "PNL"
        << setw(10) << "HPT"
        << setw(14) << "BPS" << "\n";
        
    for (string symbol : symbols){
        for (int date: dates){
            vector<TradeData> oneday_order = total_orders[{date, symbol}];
            for (int i = show_range.first; i < show_range.second; i++){
                TradeData order = oneday_order[i];
                if (order.date == 0) continue;
                cout << setw(10) << order.date
                    << setw(10) << order.symbol
                    << setw(10) << order.ID
                    << setw(12) << order.enter_time
                    << setw(12) << order.enter_price
                    << setw(14) << order.order_volume
                    << setw(10) << order.volume
                    << setw(12) << order.exit_time
                    << setw(12) << order.exit_price
                    << setw(8) << order.ls
                    << setw(10) << fixed << setprecision(2) << order.pnl
                    << setw(10) << fixed << order.HPT
                    << setw(14) << fixed << setprecision(2) << order.bps
                    << endl;
            }
        }
    }
    cout << endl;
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["get_order_info"] = duration.count();
}



void backtest::base_eval(vector<TradeData> vec, int date, string symbol){
    const vector<TradeData> & orders = vec;
    
    vector<float> accumulated_pnl;
    current_statistics cs = {0,0,0,0,0,0,0,0,0,0,0,0,accumulated_pnl};
    
    for (TradeData order: orders){
        if (order.pnl > 0){
            cs.profit_count++;
            cs.profit_sum += order.pnl;
        } else{
            cs.loss_count++;
            cs.loss_sum += order.pnl;
        }
        
        if (order.ls == 0){
            cs.long_order_count++;
            cs.long_order_sum += order.pnl;
        } else{
            cs.short_order_count++;
            cs.short_order_sum += order.pnl;
        }
        cs.volume += order.volume;
        cs.sum_pnl += order.pnl;
        cs.HPT_sum += order.HPT;
        cs.sum_bps += order.bps;
        if (cs.accumulated_pnl.size() == 0){
            cs.accumulated_pnl.push_back(order.pnl);
        } else{
            float temp = cs.accumulated_pnl[cs.accumulated_pnl.size()-1];
            cs.accumulated_pnl.push_back(order.pnl + temp);
        }
    }
    total_metrics[{date, symbol}] = cs;
    //cout << "base_eval Done" << " date = "<< date << " symbol = "<< symbol <<endl;
}



Metrics backtest::eval(vector<string> symbols, vector<int> dates, bool print = true){
    auto start = std::chrono::high_resolution_clock::now();

    float sum_pnl = 0.0f;
    int volume = 0;
    float sum_bps = 0.0f;
    int long_order_count = 0;
    int short_order_count = 0;
    int long_order_sum = 0;
    int short_order_sum = 0;
    float profit_sum = 0.0f;
    int profit_count = 0;
    float loss_sum = 0.0f;
    int loss_count = 0;
    int HPT_sum = 0;
    for (string symbol: symbols){
        for (int date: dates){
            current_statistics& temp = total_metrics[{date,symbol}];
            sum_pnl += temp.sum_pnl;
            volume += temp.volume;
            sum_bps += temp.sum_bps;
            long_order_count += temp.long_order_count;
            short_order_count += temp.short_order_count;
            long_order_sum += temp.long_order_sum;
            short_order_sum += temp.short_order_sum;
            profit_sum += temp.profit_sum;
            profit_count += temp.profit_count;
            loss_sum += temp.loss_sum;
            loss_count += temp.loss_count;
            HPT_sum += temp.HPT_sum;
        }
    }
    
    float total_pnl = sum_pnl;
    float profit_to_loss_ratio = (loss_sum != 0) ? profit_sum / (-loss_sum) : 0.0f;
    int number_of_orders = long_order_count + short_order_count;
    int total_volume = volume;
    float volumes_per_order = (number_of_orders != 0) ? static_cast<float>(total_volume) / number_of_orders : 0.0f;
    float win_rate = (number_of_orders != 0) ? static_cast<float>(profit_count) / number_of_orders : 0.0f;
    float HPT = (number_of_orders != 0) ? static_cast<float>(HPT_sum) / number_of_orders : 0.0f;
    float avg_pnl = (number_of_orders != 0) ? total_pnl / number_of_orders : 0.0f;
    float avg_long_pnl = (long_order_count != 0) ? static_cast<float>(long_order_sum) / long_order_count : 0.0f;
    float avg_short_pnl = (short_order_count != 0) ? static_cast<float>(short_order_sum) / short_order_count : 0.0f;
    float avg_bps = (total_volume != 0) ? sum_bps / total_volume : 0.0f;
    
    if (print){ // show the metrics vertically
        std::cout << "Metrics of the backtest:" << std::endl;
        std::cout << std::setw(20) << "metrics" << std::setw(20) << "value" << std::endl;
        std::cout << std::setw(20) << "total_pnl" << std::setw(20) << total_pnl << std::endl;
        std::cout << std::setw(20) << "profit_to_loss_ratio" << std::setw(20) << profit_to_loss_ratio << std::endl;
        std::cout << std::setw(20) << "number_of_orders" << std::setw(20) << number_of_orders << std::endl;
        std::cout << std::setw(20) << "total_volume" << std::setw(20) << total_volume << std::endl;
        std::cout << std::setw(20) << "volumes_per_order" << std::setw(20) << volumes_per_order << std::endl;
        std::cout << std::setw(20) << "win_rate" << std::setw(20) << win_rate << std::endl;
        std::cout << std::setw(20) << "HPT" << std::setw(20) << HPT << std::endl;
        std::cout << std::setw(20) << "avg_pnl" << std::setw(20) << avg_pnl << std::endl;
        std::cout << std::setw(20) << "avg_long_pnl" << std::setw(20) << avg_long_pnl << std::endl;
        std::cout << std::setw(20) << "avg_short_pnl" << std::setw(20) << avg_short_pnl << std::endl;
        std::cout << std::setw(20) << "avg_bps(free of fee)" << std::setw(20) << avg_bps << std::endl << endl;
    }
    
    Metrics result = {total_pnl,
                    profit_to_loss_ratio,
                    number_of_orders,
                    total_volume,
                    volumes_per_order,
                    win_rate,
                    HPT,
                    avg_pnl,
                    avg_long_pnl,
                    avg_short_pnl,
                    avg_bps};

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["eval"] = duration.count();
    return result;
}


void backtest::get_log(vector<string> symbols, vector<int> dates, pair<int, int> show_range){
    cout << "Logs: " << endl;
    stringstream ss;
    ss << setw(6) << "Type "
        << setw(10) << "ID"
        << setw(8) << "Symbol"
        << setw(10) << "time"
        << setw(8) << "volume"
        << setw(8) << "price"
        << setw(10) << "position"
        << setw(14) << "open_orders";
    cout << ss.str() << endl;
    for (string symbol : symbols){
        for (int date: dates){
            for (int i = show_range.first; i < show_range.second; i++){
                cout << total_logs[{date, symbol}][i];
            }
        }
    }
    cout << endl << endl;
}

void backtest::get_targets(){
    cout << "Targets: " << endl;
    int n = 0;
    for (string symbol : targets){
        n++;
        if (n != targets.size())
            cout << symbol << ", ";
        else
            cout << symbol << endl;
    }
    cout << endl;
}

void backtest::get_dates(){
    cout << "Dates: " << endl;
    int n = 0;
    for (int date : dates){
        n++;
        if (n != dates.size())
            cout << date << ", ";
        else
            cout << date << endl;
    }
    cout << endl;
}


void backtest::plot(vector<string> symbols, vector<int> dates){
    cout << "Plot: " << endl;
    auto start = chrono::high_resolution_clock::now();
    
    vector<float> accumulated_pnl;
    bool flag = true; // Used to control the way to add number into accumulated_pnl
    
    for (string symbol: symbols){
        accumulated_pnl.clear();
        flag = true;
        
        for (int date: dates){
            current_statistics& temp = total_metrics[{date,symbol}];
            
            if (flag){
                for (float i: temp.accumulated_pnl){
                    accumulated_pnl.push_back(i);
                }
            } else {
                float accum_pnl_of_last_slot = accumulated_pnl[accumulated_pnl.size()-1];
                for (float i: temp.accumulated_pnl){
                    accumulated_pnl.push_back(i+accum_pnl_of_last_slot);
                }
            }
            flag = false;
        }
        cout << setw(20)<< "Symbol: "<< symbol << endl;
        base_plot(accumulated_pnl);
    }
    cout << endl;
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["plot"] = duration.count();
}


void backtest::base_plot(vector<float> accumulated_pnl){
    
    int X_num = 100; int y_num = 20;
    unordered_map<int, vector<int>> points;
    
    int scaling_X = 1 + static_cast<int>(accumulated_pnl.size() / X_num);
    
    // resample and find maxY and minY
    vector<float> resampled_pnl;
    vector<int> resampled_x;
    int count = 0; int maxY=-1000000; int minY = 100000;
    for (float i : accumulated_pnl){
        if (count % scaling_X == 0){
            if (i > maxY){
                maxY = i;
            } else if (i < minY){
                minY = i;
            }
            resampled_pnl.push_back(i);
            resampled_x.push_back(count);
        }
        count++;
    }

    // scale the y points
    int scaling_Y = static_cast<int>((maxY - minY) / y_num);
    for (int i = 0; i < resampled_pnl.size(); i++){
        int y = static_cast<int>(resampled_pnl[i] / scaling_Y);
        points[y].push_back(static_cast<int>(resampled_x[i] / scaling_X));
    }

    cout << setw(20) << "Accumulated PnL " << "(*"<< scaling_Y << " CNY)" << endl;
    
    for (int i = static_cast<int>(maxY/scaling_Y); i >= static_cast<int>(minY/scaling_Y); i--) {
        cout << setw(20) << fixed << setprecision(2) << i << " | ";
        if (points[i].size() == 0){
            continue;
        }
        sort(points[i].begin(), points[i].end());
        
        int cc = 0;
        for (int j = 0; j < X_num; j++) {
            if (j == points[i][cc]){
                cout << "*";
                if (cc < points[i].size() - 1)
                    cc++;
            } else{
                cout << " ";
            }
        }
        cout << endl;
    }
    
    std::cout << std::setw(21) << " ";
    for (int i=0;i<X_num+10;i++){
        cout << "_";
    }
    cout << endl;
    cout << setw(20) << "Order Num";
    for (int j = 0; j < X_num; ++j) {
        if (j % 20 == 0)
            cout << setw(20) << (j+1) * scaling_X << " ";
    }
    cout << endl << endl;
}


void backtest::opt_strategy(vector<string> symbols, vector<int> dates, ParamRange pr, vector<string> keys){
    
    auto start = chrono::high_resolution_clock::now();
    vector<Metrics> results;
    vector<string> params;
    cout << "Grid Searching Begin "<< endl;
    int n = 0;
    stringstream ss;
    for (float open_long: pr.open_longs){
        for (float open_short: pr.open_shorts){
            for (float close_long: pr.close_longs){
                for (float close_short: pr.close_shorts){
                    Param para = {open_long, open_short, close_long, close_short};
                    acc_run(symbols, dates, para);
                    results.push_back(eval(symbols, dates, false));
                    ss << open_long << " " << open_short << " " << close_long << " "<< close_short;
                    params.push_back(ss.str());
                    ss.str("");
                    cout << " param " << n++ << " Done!"<< endl;
                }
            }
        }
    }
    
    for (string key: keys){
        
        if (key == "avg_pnl"){
            std::sort(results.begin(), results.end(), [](const Metrics& a, const Metrics& b) {
                return a.avg_pnl > b.avg_pnl;
            });
            cout << "Optimal Average PnL: " << endl;
            
        } else if (key == "total_pnl"){
            std::sort(results.begin(), results.end(), [](const Metrics& a, const Metrics& b) {
                return a.total_pnl > b.total_pnl;
            });
            cout << "Optimal Total PnL: " << endl;
        }
        
        for (string metric_name: {
                "param",
                "total_pnl",
                "profit_to_loss_ratio",
                "number_of_orders",
                "total_volume",
                "win_rate",
                "HPT",
                "avg_pnl",
                "avg_bps"
            }){
                if (metric_name == "profit_to_loss_ratio"){
                    cout << setw(25) << metric_name << " ";
                } else{
                    cout << setw(15) << metric_name << " ";
                }
        }
        cout << endl;
        
        int count = 0;
        for (Metrics result: results){
            cout << setw(15) << params[count] << " ";
            cout << setw(15) << result.total_pnl << " ";
            cout << setw(25) << result.profit_to_loss_ratio << " ";
            cout << setw(15) << result.number_of_orders << " ";
            cout << setw(15) << result.total_volume << " ";
            cout << setw(15) << result.win_rate << " ";
            cout << setw(15) << result.HPT << " ";
            cout << setw(15) << result.avg_pnl << " ";
            cout << setw(15) << result.avg_bps << " " << endl;
            count++;
        }
        cout << endl;
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    running_times["opt_strategy"] = duration.count();
}
