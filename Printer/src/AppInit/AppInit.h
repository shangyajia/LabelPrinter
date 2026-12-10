#pragma once

class AppInit
{
public:
	AppInit();
	void createDir();
	void initDB();
	void initFromDB();
	void loadCfg();
	void saveLineLabels();
	static void saveCfg();
};
