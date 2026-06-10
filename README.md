# Backtest Framework User Guide

## 1. Import the Package

Import the backtest framework:

```python
from backtest.backtest import backtest as bt
```

---

## 2. Create a Custom Strategy

### Overview

Custom strategies must be implemented as Python classes and follow these requirements:

1. Define a class variable `params`
2. Implement `__init__`
3. Implement `next`
4. Implement `limit_price`

During backtesting, the framework iterates through every tick in the dataset. At each tick, it calls:

```python
next(self, index)
```

where `index` is the current row index of the data. Users can define trading actions such as opening positions, closing positions, buying, and selling.

### 2.0 Create the Strategy Class

Your strategy must inherit from `backtest`:

```python
class MyStrategy(bt):
    pass
```

### 2.1 Class Variable `params`

Before `__init__`, define a dictionary named `params` containing all strategy parameters (e.g., thresholds).

Example:

```python
params = {
    "threshold": 0.5,
    "threshold2": 0.2
}
```

This makes parameter optimization easier later.

### 2.2 `__init__` Function

You may leave it empty:

```python
def __init__(self):
    pass
```

Or define custom variables that are not part of parameter optimization.

### 2.3 `next` Function

Required signature:

```python
def next(self, index):
    pass
```

Access market data through:

```python
self.data
```

Example:

```python
score = self.data.loc[index, "score"]
```

### Trading Functions

#### Buy

```python
self.buy(limit_price, volume, comment)
```

Parameters:

- `limit_price`: order price
- `volume`: order quantity
- `comment`: remarks

The framework automatically creates, processes, and records the order.

#### Sell

```python
self.sell(limit_price, volume, comment)
```

Parameters are identical to `buy()`.

#### Close Position

```python
self.close(
    limit_price,
    order_id,
    comment,
    stop_loss_type=None,
    force_close=False
)
```

Parameters:

- `limit_price`: order price
- `order_id`: target order ID
- `comment`: remarks
- `stop_loss_type`: used internally by stop-loss/take-profit modules
- `force_close`: force liquidation

Notes:

- The framework submits an opposite-direction order with the same volume.
- Complete execution is not guaranteed.
- Set `force_close=True` when liquidation must be completed (e.g., end of trading day).
- Partial closes generate a new order record with format:

```text
ID_n
```

where:

- `ID` = original order ID
- `n` = remaining volume

### Account Status Functions

#### Get Open Positions

```python
self.get_open_position()
```

Returns all currently open order IDs.

#### Get Configuration Values

```python
self.get_configs("max_net_position")
```

Returns the value of a configuration parameter.

#### Get Current Position

```python
self.get_position()
```

Returns the current net position.

### Order Dictionary

Order information is stored in:

```python
self.order_info[id][field]
```

Structure:

```python
{
    id: {
        "enter_time": None,
        "enter_price": None,
        "exit_time": None,
        "exit_price": None,
        "date": None,
        "symbol": None,
        "ls": None,
        "order_volume": None,
        "volume": None,
        "HPT": None,
        "pnl": None,
        "comment": None
    }
}
```

Field descriptions:

- `ls`: position direction (`l` = long, `s` = short)
- `order_volume`: submitted volume
- `volume`: executed volume
- `HPT`: holding period time
- `pnl`: profit and loss
- `symbol`: contract name

### 2.4 `limit_price` Function

Required function:

```python
def limit_price(self, bs, volume):
    pass
```

Parameters:

- `bs`: buy/sell indicator
- `volume`: order size

This function determines the order price and is also used by automatic stop-loss/take-profit modules.

### 2.5 Additional Functions

Users may define any additional helper functions as needed.

### 2.6 Example Strategy Logic

Parameters:

- `threshold`: entry threshold
- `threshold2`: exit threshold

Logic:

- Open long when `score > threshold`
- Open short when `score < -threshold`
- Close long when `score < -threshold2`
- Close short when `score > threshold2`

---

## 3. Running a Strategy

### 3.1 Load Configuration File

Configuration files use YAML format.

### 3.1.1 Configuration Parameters

| Parameter | Description |
|------------|------------|
| stop_loss_limit | Stop-loss percentage |
| stop_profit_limit | Take-profit percentage |
| close_before | Minutes before session close to start liquidation |
| start_date | Backtest start date |
| end_date | Backtest end date |
| MaxSellVol | Maximum sell volume per tick |
| MaxBuyVol | Maximum buy volume per tick |
| execution_prob | Order execution probability |
| max_net_position | Maximum net position |
| trading_times | Trading sessions by contract |
| commission | Commission settings by contract |

Example trading session format:

```python
{
    "contract": [
        [[9,0,0],[11,30,0]],
        [[13,30,0],[15,0,0]]
    ]
}
```

Commission example:

```python
{
    "contract": {
        "contract_multiplier": 5,
        "type": "fix",
        "open": 3,
        "close_yesterday": 3,
        "close_today": 3
    }
}
```

`type` can be:

- `fix`
- `percent`

### 3.1.2 Initialize Backtest Engine

```python
backtrader = bt(config_file="config.yaml")
```

---

## 3.2 Load Data

Two methods are supported.

### Method A: Raw Data

```python
backtrader.add_data()
```

Requirements:

1. `time` column must be integer.
2. Must contain `lastPx`.
3. Market depth must be greater than or equal to configured `depth`.

Example fields:

```text
askPx1
askPx2
askVlm1
askVlm2
bidPx1
bidPx2
bidVlm1
bidVlm2
```

### Method B: Processed Data

```python
backtrader.add_processed_data()
```

Requirements:

- A `datetime` column exists.
- Millisecond precision.
- Sorted in ascending order.

---

## 4. Backtesting

Run:

```python
backtrader.run()
```

### 4.1 Parameters

#### param

Shared parameter dictionary applied to all contracts.

#### separate_param

Contract-specific parameters:

```python
{
    target_id: param
}
```

#### targets

List of contract IDs to test.

#### eval

- `True`: generate evaluation metrics and plots.
- `False`: output final PnL only.

#### Plot_type

- `1`: x-axis = order sequence
- `2`: x-axis = settlement time

#### If_log

- `True`: record logs
- `False`: disable logging

---

## 5. Parameter Optimization

Run:

```python
backtrader.opt_strategy()
```

### 5.1 Parameters

#### Targets

List of contract IDs.

#### Params_range

Parameter search space:

```python
{
    para1: list1,
    para2: list2
}
```

#### Type

Optimization mode:

##### Type = 1

Each `(parameter, contract, date)` combination becomes a task in the process pool.

##### Type = 2

For each contract, call `run()` for every parameter combination.

### 5.2 Results

Output file:

```text
opt_param_<contract>.csv
```

Columns:

| Column | Description |
|----------|----------|
| target | Contract |
| pnl | Total profit and loss |
| param | Parameter set |
| count | Number of orders |
| pertrade | Average PnL per trade |
| avg_HPT | Average holding period |

---

## 6. Additional Utilities

### Trading Time Parser

```python
backtrader.parse_trading_time(data)
```

Automatically generates the trading session dictionary.

Supports up to:

- Morning session
- Afternoon session
- Night session

Special session structures may require manual adjustment.

### Get Contract List

```python
backtrader.get_target_list()
```

or

```python
backtrader.targets
```

### Get Orders

```python
backtrader.get_aggregate_order()
```

or

```python
backtrader.total_orders
```

### Get Logs

```python
backtrader.total_log
```

### Get Trading Sessions

```python
backtrader.trading_times
```

Dictionary format:

```python
backtrader.trading_times[contract_name]
```

Returns the trading schedule for a specific contract.
