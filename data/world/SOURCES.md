# 航线数据库来源及再分发

2026-12-12 本机制作。机场参考 OurAirports 公有领域数据 https://ourairports.com/data/ 。
航线来自 OpenFlights / Airline Route Mapper，2014 年 6 月停止更新，https://openflights.org/data.php 。
派生数据库 airports.tsv、labels.tsv、network.tsv 及 SQLite 数据库 按 ODbL 1.0 提供，https://opendatacommons.org/licenses/odbl/1-0/ 。
单项内容参考 DbCL 1.0 https://opendatacommons.org/licenses/dbcl/1-0/ 。网站 /data/flight.sqlite 提供完整派生数据库。

航线端点筛选有定期服务的三字码大中小机场。保留历史记录中 stops=0 且两端代码仍匹配的有向边，按有序机场对去重。机场代码、场址及名称可能发生历史变更，未逐项核验。机场目录同时保留不在历史网络中的有三字码大中小机场，空缺航线不进行推测。部分中文检索名手工补充。
每行以制表符分隔，依次为合成航段 ID、起点、终点、球面距离公里、估算空中分钟。半径 6371 km，距离四舍五入，最小 1 km，时间为 20 + 60 × km / 800 后取整。不含落地衔接、班期和候机，不用于购票或导航。
原始输入与 SHA256 校验值
https://davidmegginson.github.io/ourairports-data/airports.csv
59d6dd5e2caf6c7fe6ef44d7d61b2d8f5d98698cf3f9879437e55631a95b262e
https://raw.githubusercontent.com/jpatokal/openflights/master/data/routes.dat
bd373706238134f619c624c606dccc74c05c2582a977c489c81de501735f2390
世界轮廓使用 Natural Earth 1:110m，经 world-atlas 转换，仅作航线示意。
合肥观测回放来自 adsb.lol，https://www.adsb.lol/docs/open-data/api 。2026-12-17 00:50:52 UTC 的 60 海里区域快照，经字段整理发布于 /hefei-observation.json ，遵循 ODbL 1.0。记录的坐标与位置年龄仅代表采集时刻。
