# 条码打印 DB

## 一、Database

SERVICE: 通过环境变量 `DB_IP` 配置
DATABASE: `label`
MySQL: `5.5.61`
字符集: `utf8`

截至 2026-12-15，线上共 **24 张表**：

- InnoDB 20 张：具备事务与行锁能力
- MyISAM 4 张：`label_format`、`label_print_record`、`label_pwd`、`table_desc`
- 线上无存储过程；`serial_no` 与 `sn_update_per_batch` 上各有 3 个审计触发器（INSERT/UPDATE/DELETE，见第 18 节与第 21 节）

> 本文档以 2026-12-14 线上 `SHOW CREATE TABLE` 为准，已修正旧文档中
> `pkg_rule`、`odd_lot`、`serial_no`、`lot_no`、`sn_update_per_batch` 等表的结构和索引偏差。
>
> 设计约定：`generated_label` 的 `FOR UPDATE` 必须走 `idx_cust_pn` 精确锁定
> `(customerCode, udePn)`，因此不要再加 `customerCode` / `udePn` 的单列索引，
> 否则 MySQL 5.5 优化器可能选到低区分度的单列索引而扩大锁范围。

## 二、表清单

| 表名 | 引擎 | 用途 |
| --- | --- | --- |
| `generated_label` | InnoDB | 生成的标签 |
| `label_field` | InnoDB | 标签变量字段名称 |
| `label_format` | MyISAM | 标签格式 |
| `label_group` | InnoDB | 标贴规范分群码 |
| `label_package_type` | InnoDB | 包装类型字典 |
| `label_print_record` | MyISAM | 标签打印记录 |
| `label_pwd` | MyISAM | 标签用户密码 |
| `label_var` | InnoDB | 客户标签变量 |
| `lot_base` | InnoDB | 批号进制规则 |
| `lot_no` | InnoDB | 批号记录 |
| `lot_update_rule` | InnoDB | 批号更新时间 |
| `odd_lot` | InnoDB | 尾数标签数量 |
| `odd_lot_rule` | InnoDB | 包装尾数规则 |
| `pkg_pn` | InnoDB | 包装料号 |
| `pkg_rule` | InnoDB | 包装规则 |
| `printed_qty_rec` | InnoDB | 客户 PO 打印数量记录 |
| `serial_no` | InnoDB | 流水号记录 |
| `serial_no_log` | InnoDB | 流水号变更日志 |
| `sn_base` | InnoDB | 流水号进制规则 |
| `sn_update_per_batch` | InnoDB | 流水号每批更新 |
| `sn_update_per_batch_log` | InnoDB | 流水号每批更新变更日志 |
| `sn_update_rule` | InnoDB | 流水号更新时间 |
| `supplier_code` | InnoDB | 供应商代码 |
| `table_desc` | MyISAM | 表字段描述 |

## 三、Table

### 1. 生成的标签

```sql
CREATE TABLE `generated_label` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `createAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '创建时间',
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `udePn` varchar(30) NOT NULL DEFAULT '' COMMENT 'UDE料号',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `pkgTypes` varchar(255) NOT NULL DEFAULT '' COMMENT '打包方式',
  `nextPkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '下一个包装类型',
  `batchQty` int(11) NOT NULL DEFAULT '0' COMMENT '成品批量',
  `labelQty` int(11) NOT NULL DEFAULT '0' COMMENT '生成标签数量',
  `printUserId` varchar(30) NOT NULL DEFAULT '',
  `label` mediumtext NOT NULL COMMENT '标签',
  PRIMARY KEY (`id`),
  KEY `idx_cust_pn` (`customerCode`,`udePn`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='生成的标签';
```

`nextPkgType` 为空时表示本次所有标签列印完毕。列印标签时由内向外，例如
`tray -> 小箱 -> 大箱`。

实现注意：

- 读取最新包装进度必须使用不包含 `label` 大字段的投影，否则 `label` 超过
  ormpp 的 64KB 结果缓冲时，`mysql_stmt_fetch` 会返回截断，整行结果可能静默变空。
- `getNextPkgTypeForUpdate` 的 `FOR UPDATE` 依赖 `idx_cust_pn` 锁定
  `(customerCode, udePn)`。

### 2. 标签字段名称

```sql
CREATE TABLE `label_field` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `fieldZH` varchar(30) NOT NULL DEFAULT '' COMMENT '字段中文',
  `fieldEN` varchar(30) NOT NULL DEFAULT '' COMMENT '字段英文',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_field` (`fieldZH`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='字段名称';
```

### 3. 标签格式

```sql
CREATE TABLE `label_format` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `pol` varchar(30) NOT NULL DEFAULT '' COMMENT 'Place of Receipt 收货地',
  `labelType` varchar(30) NOT NULL DEFAULT '' COMMENT '标签类型: 大箱、小箱、Tray盘',
  `fmt` text NOT NULL COMMENT '标签格式',
  `lastModifyUser` varchar(30) NOT NULL DEFAULT '' COMMENT '最后修改人',
  `lastModifyTime` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '最后修改时间',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`pol`,`labelType`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COMMENT='标签格式';
```

> 本表当前为 MyISAM，编辑时是表级锁，且不具备崩溃恢复能力。

### 4. 标贴规范分群码

```sql
CREATE TABLE `label_group` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `groupId` varchar(30) NOT NULL DEFAULT '' COMMENT '分群码',
  `customerId` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_field` (`customerId`,`groupId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='标贴规范分群码';
```

### 5. 包装类型字典

```sql
CREATE TABLE `label_package_type` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `pkgTypeZH` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型中文',
  `pkgTypeEN` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型英文',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_pkgTypeEN` (`pkgTypeEN`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='包装类型';
```

### 6. 标签打印记录

```sql
CREATE TABLE `label_print_record` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `recordTime` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '记录时间',
  `lineId` varchar(30) NOT NULL DEFAULT '' COMMENT '线别',
  `woID` varchar(30) NOT NULL DEFAULT '' COMMENT '工单号',
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `pol` varchar(30) NOT NULL DEFAULT '' COMMENT '出货地',
  `labelType` varchar(30) NOT NULL DEFAULT '' COMMENT '标签类型: 大箱、小箱、Tray盘',
  `label` text NOT NULL COMMENT '标签',
  `trxGuid` varchar(100) NOT NULL DEFAULT '' COMMENT '交易ID',
  PRIMARY KEY (`id`),
  KEY `idn_time` (`recordTime`),
  KEY `idx_trxGuid` (`trxGuid`),
  KEY `idx_wo_time` (`woID`,`recordTime`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COMMENT='标签打印记录';
```

`idx_wo_time` 同时覆盖 `WHERE woID = ?` 与 `ORDER BY recordTime DESC`；
`idx_trxGuid` 供客户端按交易 ID 反查打印记录。

> 本表当前为 MyISAM，高频写入使用表级锁，建议后续迁移到 InnoDB。

### 7. 标签用户密码

```sql
CREATE TABLE `label_pwd` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `userId` varchar(30) NOT NULL DEFAULT '' COMMENT '工号',
  `userName` varchar(30) NOT NULL DEFAULT '' COMMENT '姓名',
  `pwd` varchar(30) NOT NULL DEFAULT '' COMMENT '密码',
  `permission` tinyint(4) NOT NULL DEFAULT '0' COMMENT '权限,0:初级,1:中级,2:高级',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`userId`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8 COMMENT='标签用户密码';
```

> `pwd` 当前为明文存储，且表为 MyISAM。后续应改为哈希存储并迁移至 InnoDB。

### 8. 客户标签变量

```sql
CREATE TABLE `label_var` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `varType` varchar(30) NOT NULL DEFAULT '' COMMENT '变量类型: dateCode,sn,udePn....',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`pkgType`,`varType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='标签变量';
```

代码中对应结构体为 `LabelVar`，线上表名以 `label_var` 为准。

### 9. 批号进制规则

```sql
CREATE TABLE `lot_base` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `base` int(11) NOT NULL DEFAULT '0' COMMENT '进制',
  `lotLength` tinyint(4) NOT NULL DEFAULT '0' COMMENT '批号长度',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`base`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='批号进制规则';
```

### 10. 批号记录

```sql
CREATE TABLE `lot_no` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `udePn` varchar(30) NOT NULL DEFAULT '' COMMENT 'UDE料号',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `lot` varchar(30) NOT NULL DEFAULT '' COMMENT '上次打印lot',
  `cycleRule` char(1) NOT NULL DEFAULT '' COMMENT '更新规则Y/M/D',
  `cycleKey` varchar(10) NOT NULL DEFAULT '' COMMENT '周期键:年2025/月202511/日20251130',
  `userId` varchar(255) DEFAULT '' COMMENT '最后修改人',
  `updateAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '修改时间',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`udePn`,`cycleRule`,`cycleKey`,`pkgType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='批号记录';
```

唯一键必须包含 `(customerCode, udePn, cycleRule, cycleKey)` 四列，否则跨周期
INSERT 会与历史周期记录撞键。`FOR UPDATE` 依赖该唯一键精确锁行。

### 11. 批号更新时间

```sql
CREATE TABLE `lot_update_rule` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `updateRule` varchar(30) NOT NULL DEFAULT '' COMMENT '批号更新时间(D-天,M-月,Y-年)',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='批号更新时间';
```

### 12. 尾数标签数量

```sql
CREATE TABLE `odd_lot` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `createAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '创建时间',
  `woId` varchar(30) NOT NULL DEFAULT '' COMMENT '工单号',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `printPkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '打印包装类型',
  `capacity` int(11) NOT NULL DEFAULT '0' COMMENT '收容数',
  `isPrinted` tinyint(4) NOT NULL DEFAULT '0' COMMENT '是否已打印',
  PRIMARY KEY (`id`),
  KEY `idx_wo_print_isPrinted_capacity` (`woId`,`printPkgType`,`isPrinted`,`capacity`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='尾数标签数量';
```

> 本表线上**没有** `qty` 列，也**没有唯一键**；索引是非唯一索引
> `idx_wo_print_isPrinted_capacity`，用于尾数查询与 `FOR UPDATE`。

### 13. 包装尾数规则

```sql
CREATE TABLE `odd_lot_rule` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerId` varchar(30) NOT NULL DEFAULT '' COMMENT '客户ID',
  `pn` varchar(30) NOT NULL DEFAULT '' COMMENT '料号',
  `lessThanQty` tinyint(4) NOT NULL DEFAULT '0' COMMENT '尾数数量',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `printPkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '打印包装类型',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_pkgType` (`customerId`,`pn`,`pkgType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='包装尾数规则';
```

### 14. 包装料号

```sql
CREATE TABLE `pkg_pn` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `pn` varchar(30) NOT NULL DEFAULT '' COMMENT '料号',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_pkgType` (`pn`,`pkgType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='包装料号';
```

### 15. 包装规则

```sql
CREATE TABLE `pkg_rule` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `pkgCate` varchar(30) NOT NULL DEFAULT '' COMMENT '包装方式',
  `pkgType` varchar(255) NOT NULL DEFAULT '' COMMENT '包装类型',
  `snCmt` varchar(255) NOT NULL DEFAULT '' COMMENT '流水号备注:SELF-从1开始',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`pkgCate`,`pkgType`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='包装规则';
```

线上本表实际有 **5 列**，包含 `snCmt`。旧文档写成 4 列且误称没有该字段，
以本节结构为准。

插入时按包装方式流水号生成顺序插入，查询使用 `ORDER BY id`。

### 16. 客户 PO 打印数量记录

```sql
CREATE TABLE `printed_qty_rec` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerPo` varchar(30) NOT NULL DEFAULT '' COMMENT '客户PO',
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `udePn` varchar(30) NOT NULL DEFAULT '' COMMENT 'UDE料号',
  `qty` int(11) NOT NULL DEFAULT '0' COMMENT '打印数量',
  `createAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '创建时间',
  PRIMARY KEY (`id`),
  KEY `idx_po_pn` (`customerPo`,`udePn`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='客户PO打印数量记录';
```

### 17. 流水号记录

```sql
CREATE TABLE `serial_no` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `udePn` varchar(30) NOT NULL DEFAULT '' COMMENT 'UDE料号',
  `sn` varchar(30) NOT NULL DEFAULT '' COMMENT '上次打印SN',
  `cycleRule` char(1) NOT NULL DEFAULT '' COMMENT '更新规则Y/M/D',
  `cycleKey` varchar(10) NOT NULL DEFAULT '' COMMENT '周期键:年2025/月202511/日20251130',
  `userId` varchar(255) DEFAULT '' COMMENT '最有修改人',
  `updateAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '修改时间',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`udePn`,`cycleRule`,`cycleKey`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号记录';
```

唯一键为 `(customerCode, udePn, cycleRule, cycleKey)` 四列，不是旧文档写的
两列；跨周期需要保留历史行。

操作时添加行锁，`sn` 只包括序号：

```sql
START TRANSACTION;

SELECT sn FROM serial_no
WHERE customerCode = 'x' AND udePn = 'x' AND cycleRule = 'D' AND cycleKey = '20261207'
FOR UPDATE;

UPDATE serial_no
SET sn = 'x'
WHERE customerCode = 'x' AND udePn = 'x' AND cycleRule = 'D' AND cycleKey = '20261207';

COMMIT;
```

> **禁止用 `REPLACE INTO` 更新流水号**：`REPLACE` = DELETE + INSERT，会不断推高
> 自增 `id`，使 `serial_no_log` 按 id 的关联断链，且在 MySQL 5.5 的 gap lock 下
> 是死锁高发写法。服务端统一使用 `UPDATE serial_no SET sn=? WHERE ...`。
>
> 不要直接调 ormpp 的 `update(sn)`（本版本 `get_conflict_keys()` 会把第二个冲突键
> 解析成空列名，生成空列名 WHERE）。现用
> `update_s<&SerialNo::sn>(sn, where)`：只 SET `sn`，WHERE 使用转义后的字面量。

### 18. 流水号变更日志

```sql
CREATE TABLE `serial_no_log` (
  `log_id` bigint(20) unsigned NOT NULL AUTO_INCREMENT COMMENT '日志主键',
  `oper_type` char(1) NOT NULL DEFAULT '' COMMENT '操作类型 I/U/D',
  `oper_time` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '操作时间',
  `old_id` bigint(20) unsigned DEFAULT NULL COMMENT '原主键-变更前',
  `old_customerCode` varchar(30) DEFAULT NULL COMMENT '客户代码-变更前',
  `old_udePn` varchar(30) DEFAULT NULL COMMENT 'UDE料号-变更前',
  `old_sn` varchar(30) DEFAULT NULL COMMENT '上次打印SN-变更前',
  `old_cycleRule` char(1) DEFAULT NULL COMMENT '更新规则Y/M/D-变更前',
  `old_cycleKey` varchar(10) DEFAULT NULL COMMENT '周期键:年2025/月202511/日20251130-变更前',
  `old_userId` varchar(255) DEFAULT NULL COMMENT '最后修改人-变更前',
  `old_updateAt` timestamp NULL DEFAULT NULL COMMENT '修改时间-变更前',
  `new_id` bigint(20) unsigned DEFAULT NULL COMMENT '原主键-变更后',
  `new_customerCode` varchar(30) DEFAULT NULL COMMENT '客户代码-变更后',
  `new_udePn` varchar(30) DEFAULT NULL COMMENT 'UDE料号-变更后',
  `new_sn` varchar(30) DEFAULT NULL COMMENT '上次打印SN-变更后',
  `new_cycleRule` char(1) DEFAULT NULL COMMENT '更新规则Y/M/D-变更后',
  `new_cycleKey` varchar(10) DEFAULT NULL COMMENT '周期键:年2025/月202511/日20251130-变更后',
  `new_userId` varchar(255) DEFAULT NULL COMMENT '最后修改人-变更后',
  `new_updateAt` timestamp NULL DEFAULT NULL COMMENT '修改时间-变更后',
  PRIMARY KEY (`log_id`),
  KEY `idx_old_id` (`old_id`),
  KEY `idx_new_id` (`new_id`),
  KEY `idx_oper_time` (`oper_time`),
  KEY `idx_old_sn` (`old_sn`),
  KEY `idx_new_sn` (`new_sn`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号记录变更日志(前后快照)';
```

保存 `serial_no` 变更前后的完整快照，`old_*` / `new_*` 两组字段与 `serial_no`
的 8 个业务列一一对应（`id`、`customerCode`、`udePn`、`sn`、`cycleRule`、
`cycleKey`、`userId`、`updateAt`）。

写入方是挂在 `serial_no` 上的三个触发器（INSERT / UPDATE / DELETE 各一），
不是应用代码，也不是事件或存储过程：

- `I`：`serial_no` 新增行（新周期或新客户料号首打，`insertSerialNo` 的 UPDATE 影响 0 行转 INSERT）
- `U`：每次打印推进流水号（`insertSerialNo` 的 UPDATE，逐行触发，`sn` 值未变也会记录）
- `D`：删除 `serial_no` 行（应用代码中没有删除逻辑，现存的 D 记录来自人工清理）

`oper_time` 取写日志时的 `CURRENT_TIMESTAMP`。注意：`mysqldump` 在账号缺少
`TRIGGER` 权限时会静默跳过触发器，只导出表与数据，因此从线上导出的库不会
带有这三个触发器。

### 19. 流水号进制规则

```sql
CREATE TABLE `sn_base` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `base` int(11) NOT NULL DEFAULT '0' COMMENT '进制',
  `snLength` tinyint(4) NOT NULL DEFAULT '0' COMMENT '流水号长度',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`base`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号进制规则';
```

### 20. 流水号每批更新

```sql
CREATE TABLE `sn_update_per_batch` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `woId` varchar(30) NOT NULL DEFAULT '' COMMENT '工单号',
  `pn` varchar(30) NOT NULL DEFAULT '' COMMENT '料号',
  `pkgType` varchar(30) NOT NULL DEFAULT '' COMMENT '包装类型',
  `sn` varchar(30) NOT NULL DEFAULT '' COMMENT '流水号',
  `userId` varchar(255) DEFAULT '' COMMENT '最有修改人',
  `updateAt` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '修改时间',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`,`woId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号每批更新';
```

实现注意：先 `update_s<&SerialNoUpdatePerBatch::sn>(sn, 显式WHERE)`，影响 0 行
（该客户 + 料号首批）再 `insert`。失败必须抛异常回滚事务，否则批次后缀会重复。
`FOR UPDATE` 依赖 `UNIQUE KEY (customerCode, woId)` 精确锁单行，勿删该唯一索引。

### 21. 流水号每批更新变更日志

```sql
CREATE TABLE `sn_update_per_batch_log` (
  `log_id` bigint(20) unsigned NOT NULL AUTO_INCREMENT COMMENT '日志主键',
  `oper_type` char(1) NOT NULL DEFAULT '' COMMENT '操作类型 I/U/D',
  `oper_time` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '操作时间',
  `old_id` bigint(20) unsigned DEFAULT NULL COMMENT '原主键-变更前',
  `old_customerCode` varchar(30) DEFAULT NULL COMMENT '客户代码-变更前',
  `old_woId` varchar(30) DEFAULT NULL COMMENT '工单号-变更前',
  `old_pn` varchar(30) DEFAULT NULL COMMENT '料号-变更前',
  `old_pkgType` varchar(30) DEFAULT NULL COMMENT '包装类型-变更前',
  `old_sn` varchar(30) DEFAULT NULL COMMENT '流水号-变更前',
  `old_userId` varchar(255) DEFAULT NULL COMMENT '最后修改人-变更前',
  `old_updateAt` timestamp NULL DEFAULT NULL COMMENT '修改时间-变更前',
  `new_id` bigint(20) unsigned DEFAULT NULL COMMENT '原主键-变更后',
  `new_customerCode` varchar(30) DEFAULT NULL COMMENT '客户代码-变更后',
  `new_woId` varchar(30) DEFAULT NULL COMMENT '工单号-变更后',
  `new_pn` varchar(30) DEFAULT NULL COMMENT '料号-变更后',
  `new_pkgType` varchar(30) DEFAULT NULL COMMENT '包装类型-变更后',
  `new_sn` varchar(30) DEFAULT NULL COMMENT '流水号-变更后',
  `new_userId` varchar(255) DEFAULT NULL COMMENT '最后修改人-变更后',
  `new_updateAt` timestamp NULL DEFAULT NULL COMMENT '修改时间-变更后',
  PRIMARY KEY (`log_id`),
  KEY `idx_old_id` (`old_id`),
  KEY `idx_new_id` (`new_id`),
  KEY `idx_oper_time` (`oper_time`),
  KEY `idx_old_sn` (`old_sn`),
  KEY `idx_new_sn` (`new_sn`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号每批更新变更日志(前后快照)';
```

写入方是挂在 `sn_update_per_batch` 上的三个触发器
`trg_sn_update_per_batch_ai` / `trg_sn_update_per_batch_au` / `trg_sn_update_per_batch_ad`
（AFTER INSERT / UPDATE / DELETE，各写一条 `oper_type` 为 `I`/`U`/`D` 的记录）：
`I` 只填 `new_*`、`D` 只填 `old_*`、`U` 同时填前后快照。结构与触发器脚本见
`.workbuddy/backup/sn_update_per_batch_log_20261215/create_table.sql` 与 `create_triggers.sql`。
与 `serial_no_log` 同理：无 `TRIGGER` 权限的 `mysqldump` 不会导出触发器，整库覆盖导入后需重建。

### 22. 流水号更新时间

```sql
CREATE TABLE `sn_update_rule` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerCode` varchar(30) NOT NULL DEFAULT '' COMMENT '客户代码',
  `updateRule` varchar(30) NOT NULL DEFAULT '' COMMENT '流水号更新时间(D-天,M-月,Y-年)',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_idx` (`customerCode`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='流水号更新时间';
```

### 23. 供应商代码

```sql
CREATE TABLE `supplier_code` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `customerId` varchar(30) NOT NULL DEFAULT '' COMMENT '客户ID',
  `supplierCode` varchar(30) NOT NULL DEFAULT '' COMMENT '供应商代码',
  PRIMARY KEY (`id`),
  UNIQUE KEY `unique_pkgType` (`customerId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8 COMMENT='供应商代码';
```

### 24. 表字段描述

```sql
CREATE TABLE `table_desc` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `tableName` varchar(30) NOT NULL DEFAULT '',
  `fieldName` varchar(30) NOT NULL DEFAULT '',
  `zh` varchar(30) NOT NULL DEFAULT '',
  `frontEndDesc` varchar(30) NOT NULL DEFAULT '',
  PRIMARY KEY (`id`),
  UNIQUE KEY `tableName_fieldName` (`tableName`,`fieldName`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;
```

> 本表当前为 MyISAM。
