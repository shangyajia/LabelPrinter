#pragma once
#include <string>
#include "mysql.hpp"
#include "dbng.hpp"
using namespace ormpp;
// 序列号生成接口：流水号，批号实现
class ISequence
{
public:
	ISequence() = default;
	virtual ~ISequence() = default;
	
	virtual bool init(std::shared_ptr<dbng<mysql>> conn,const std::string& customerCode,const std::string& udePn, const std::string& prodDate, const std::string& seqInitRule)  = 0;
	virtual std::string getSequence()  = 0;
	virtual std::string sequenceInc(const std::string& seq)  = 0;
	virtual std::string getLastErr()  = 0;
	virtual bool updateSequence(std::shared_ptr<dbng<mysql>> conn, const std::string& seq) = 0;
};