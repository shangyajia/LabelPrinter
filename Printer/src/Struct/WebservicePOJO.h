#pragma once
#include <string>

//#include "JsonHelper.hpp"
#include "iguana/json_reader.hpp"
#include "iguana/json_writer.hpp"

struct WebserviceRequestPOJO
{
	std::string Input;

	REFLECTION(WebserviceRequestPOJO, Input)
};

struct WebserviceResponsePOJO
{
	int Type = 0;
	std::string Message;
	std::string Data;
	REFLECTION(WebserviceResponsePOJO, Type, Message, Data)
};