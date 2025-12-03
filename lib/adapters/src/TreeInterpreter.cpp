#include "TreeInterpreter.h"
#include <boost/variant2/variant.hpp>
#include <ranges>
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <cassert>
#include <charconv> 

using TypeHandler = std::function<ValueTypeWrapper(std::string_view, std::vector<ValueTypeWrapper>&)>;
using TypeHandlerMap = std::unordered_map<std::string_view, TypeHandler>;


/*Methods used for my own debugging of the AST/Methods
 related to getting values from AST
-------------------------------------------------------*/

void printByteRange(ts::Node node)
{
    ts::Extent<uint32_t> byte_range = node.getByteRange();
    uint32_t start = byte_range.start;
    uint32_t end = byte_range.end;
    // std::cout << "start:" << start << " | " << "end:" << end << std::endl;
    // std::cout << "-------------------------" << std::endl;
}

void TreeInterpreter::interactWithTree(ts::Node node)
{
    ts::Extent<uint32_t> range1 = node.getByteRange();
    printByteRange(node);
    // std::cout << source_code.size() << std::endl;
    // std::cout << "-------------------------" << std::endl;
    // std::cout << source_code.substr(range1.start, range1.end - range1.start) << std::endl;
    // std::cout << "-------------------------" << std::endl;
    // std::cout << "number of named children: " << node.getNumNamedChildren() << std::endl;
    // std::cout << "number of children: " << node.getNumChildren() << std::endl;
    // std::cout << "-------------------------" << std::endl;
    // std::cout << "type: " << node.getType() << std::endl;
}

void TreeInterpreter::debugRule(ts::Node ruleNode) {
    // std::cout << "Rule type: " << ruleNode.getType() << "\n";
    // std::cout << "Children:\n";
    for (size_t i = 0; i < ruleNode.getNumNamedChildren(); ++i) {
        auto child = ruleNode.getNamedChild(i);
        // std::cout << "  [" << i << "] " << child.getType() 
        //           << " = '" << lexicalLeafRetrieval(child, source_code) << "'\n";
    }
}

/*
-------------------------------------------------------*/
std::string TreeInterpreter::retrieveFileContent(std::string &path)
{
    std::ifstream ifile{path};
    if (ifile)
    {
        std::string sourcecode{""};
        std::string text{""};
        while (std::getline(ifile, text))
        {
            sourcecode = sourcecode + text + "\n";
        }
        return sourcecode;
    }
    else
    {
        std::string sourcecode{""};
        ifile.close();
        return sourcecode;
    }
}

std::string lexicalLeafRetrieval(ts::Node node, std::string &source)
{
    ts::Extent<uint32_t> range = node.getByteRange();
    uint32_t start = range.start;
    uint32_t end = range.end;
    std::string ret = source.substr(start, end - start);
    return ret;
}


/* opted to have type handling happen in seperate methods
-------------------------------------------
*/


ValueTypeWrapper handleTypeIdentifier(std::string_view parent_type, 
std::vector<ValueTypeWrapper> &children){
    assert(children.size() >= 1);
    ValueType v = boost::variant2::get<std::string>(children[0].value);
    ValueTypeWrapper vtr = v;
    return vtr;
}
/*
^ May seem redundant to have duplicate code here 
(if you see handleTypeString) but having a distinction between handling Identifiers
versus general Stringly named types from the AST gives more clarity from a developer perspective (imo!) + also allows for better enforcement of 
invariants for the TreeInterpreter class (in regards to handling types)
*/ 
ValueTypeWrapper handleTypeString(std::string_view parent_type, 
std::vector<ValueTypeWrapper> &children){
    assert(children.size() >= 1);
    ValueType v = boost::variant2::get<std::string>(children[0].value);
    ValueTypeWrapper vtr = v;
    return vtr;
}
// ^ handleTypeString accounts for BOTH types: "string_text" and "quoted_string" from the AST

ValueTypeWrapper handleTypeMapEntry(std::string_view parent_type, 
std::vector<ValueTypeWrapper> &children){
    assert(children.size() >= 2);
    std::string key = boost::variant2::get<std::string>(children[0].value);
    ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>();
    ValueTypeWrapper vtr = vt;

    ValueTypeWrapper val(children[1].value);

    vtr[key] = val;
    return vtr;
}

ValueTypeWrapper handleTypeValueMap(std::string_view parent_type, 
std::vector<ValueTypeWrapper> &children){
    if (children.empty()) {
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
        return ValueTypeWrapper(vt);
    }
    assert(children.size() >= 1);
    ValueType main_child = children[0].value;
    auto &map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(main_child);

    for(size_t i = 1; i < children.size(); i++){ 
        ValueType other_child = children[i].value;
        auto &other_child_map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(other_child);
        map.merge(other_child_map);
    }
    ValueTypeWrapper vtr = main_child;
    return vtr;
}


ValueTypeWrapper handleTypeExpressionList(std::string_view parent_type,std::vector<ValueTypeWrapper>& children) {
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list;
    list.reserve(children.size());
    for (size_t i = 0; i < children.size(); ++i) {
        list.emplace_back(children[i]);
    }
    ValueType vt = std::move(list);
    ValueTypeWrapper vtr = std::move(vt);
    return vtr;
}

ValueTypeWrapper handleTypeOther(std::string_view parent_type, std::vector<ValueTypeWrapper> &children){
    assert(children.size() >= 1);
    return children[0];
}

ValueTypeWrapper handleTypeListLiteral(std::string_view parent_type, std::vector<ValueTypeWrapper>& children) {
    if (children.empty()) {
        ValueType vt = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>{};
        return ValueTypeWrapper(vt);
    }
    // if the inner child is a list literal
    if (children.size() == 1) {
        if (auto innerList = boost::variant2::get_if<
            std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&children[0].value)) {
            return ValueTypeWrapper(*innerList); 
        }
    }
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list;
    for (auto& child : children)
        list.push_back(child);

    ValueType vt = list;
    return ValueTypeWrapper(vt);
}



static const TypeHandlerMap handlerMap{
    {"identifier", handleTypeIdentifier},
    {"string_text", handleTypeString},
    {"quoted_string", handleTypeString},
    {"map_entry", handleTypeMapEntry},
    {"value_map", handleTypeValueMap},
    {"expression_list", handleTypeExpressionList},
    {"list_literal", handleTypeListLiteral}
};

ValueTypeWrapper handleAstTypes(std::string_view parent_type, std::vector<ValueTypeWrapper> &children){
    /* down below, the lefthand expression is just "search" being initialized 
    while the righthand expression is the actual boolean expression */
    if (auto search = handlerMap.find(parent_type); search != handlerMap.end()){
        TypeHandler foundHandler = search->second;
        ValueTypeWrapper new_value = foundHandler(parent_type, children);
        return(new_value);
    }
    else{
        ValueTypeWrapper new_value = handleTypeOther(parent_type, children);
        return new_value;
    }
}

ValueTypeWrapper TreeInterpreter::WalkTreeFromStartingNode(ts::Node node)
{
    int num_of_children = node.getNumNamedChildren();
    std::string_view type = node.getType();

    if (num_of_children == 0) {
        if (type == "list_literal" || type == "value_map" || type == "expression_list") {
            std::vector<ValueTypeWrapper> children;
            if (handlerMap.contains(type)) {
                return handleAstTypes(type, children);
            }
        }
        // Regular lexical leaf, identifier, number, string, bool
        std::string text = extractStringValue(node, source_code);
        // boolean
        if (text == "true") {
            return ValueTypeWrapper(true);
        }
        if (text == "false") {
            return ValueTypeWrapper(false);
        }
        // int
        int val;
        auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), val);
        if (ec == std::errc{} && ptr == text.data() + text.size()) {
            return ValueTypeWrapper(val);
        }
        return ValueTypeWrapper(text);
    }
    std::vector<ValueTypeWrapper> childValues;
    childValues.reserve(num_of_children);
    for (int i = 0; i < num_of_children; ++i) {
        ts::Node curr_node = node.getNamedChild(i);
        ValueTypeWrapper type = WalkTreeFromStartingNode(curr_node);
        childValues.push_back(type);
    }

    if (handlerMap.contains(type)) {
    return handleAstTypes(type, childValues);
    }
    return (childValues.size() == 1) ? childValues[0] : ValueTypeWrapper{};
}


// helper methods

// Extract the text content from a node
std::string TreeInterpreter::extractStringValue(ts::Node node, std::string& source) {
    if (node.isNull()) {
        return "";
    }
    
    ts::Extent<uint32_t> range = node.getByteRange();
    std::string text = source.substr(range.start, range.end - range.start);
    
    // Remove quotes if present
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
        return text.substr(1, text.size() - 2);
    }
    
    return text;
}

// Extract integer from a node
int TreeInterpreter::extractIntValue(ts::Node node, std::string& source) {
    if (node.isNull()) {
        return 0;
    }
    
    std::string text = extractStringValue(node, source);
    try {
        return std::stoi(text);
    } catch (const std::exception& e) {
        std::cerr << "Failed to parse integer: " << text << std::endl;
        return 0;
    }
}

// Extract boolean from a node
bool TreeInterpreter::extractBoolValue(ts::Node node, std::string& source) {
    if (node.isNull()) {
        return false;
    }
    
    std::string text = extractStringValue(node, source);
    return text == "true";
}

// Extract range 
std::pair<int, int> TreeInterpreter::extractRangeTuple(ts::Node node, std::string& source) {
    if (node.isNull()) {
        return {0, 0};
    }
    
    int childCount = node.getNumNamedChildren();
    if (childCount >= 2) {
        ts::Node first = node.getNamedChild(0);
        ts::Node second = node.getNamedChild(1);
        
        int min = extractIntValue(first, source);
        int max = extractIntValue(second, source);
        
        return {min, max};
    }
    
    return {0, 0};
}

// Extract choices map for enum configs
std::unordered_map<std::string, std::string> TreeInterpreter::extractChoicesMap(
    ts::Node node, std::string& source) {
    
    std::unordered_map<std::string, std::string> choices;
    
    if (node.isNull()) {
        return choices;
    }
    
    int childCount = node.getNumNamedChildren();
    
    for (int i = 0; i < childCount; i++) {
        ts::Node entry = node.getNamedChild(i);
        
        if (std::string(entry.getType()) == "map_entry") {
            if (entry.getNumNamedChildren() >= 2) {
                ts::Node keyNode = entry.getNamedChild(0);
                ts::Node valueNode = entry.getNamedChild(1);
                
                std::string key = extractStringValue(keyNode, source);
                std::string value = extractStringValue(valueNode, source);
                
                choices[key] = value;
            }
        }
    }
    
    return choices;
}

ts::Node TreeInterpreter::findChildByNodeType(ts::Node parent, const std::string& nodeType) {
    if (parent.isNull()) {
        return ts::Node(TSNode{});
    }
    
    int childCount = parent.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = parent.getNamedChild(i);
        
        if (std::string(child.getType()) == nodeType) {
            return child;
        }
    }
    return ts::Node(TSNode{});
}

ts::Node TreeInterpreter::findMapValueByKey(ts::Node parent, const std::string& keyName, std::string& source) {
    if (parent.isNull()) {
        return ts::Node(TSNode{});
    }

    int childCount = parent.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = parent.getNamedChild(i); 

        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);

            if (extractStringValue(keyNode, source) == keyName) {
                return child.getNamedChild(1);
            }
        }
    }
    return ts::Node(TSNode{});
}

// type specific parsers
IntegerConfig TreeInterpreter::parseIntegerConfig(ts::Node node, std::string& source) {
    IntegerConfig config;
    
    int childCount = node.getNumNamedChildren();
    
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            
            std::string key = extractStringValue(keyNode, source);
            
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "range") {
                auto range = extractRangeTuple(valueNode, source);
                config.rangeMin = range.first;
                config.rangeMax = range.second;
            } else if (key == "default") {
                config.defaultValue = extractIntValue(valueNode, source);
            }
        }
    }
    
    return config;
}

BooleanConfig TreeInterpreter::parseBooleanConfig(ts::Node node, std::string& source) {
    BooleanConfig config;
    
    int childCount = node.getNumNamedChildren();
    
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            
            std::string key = extractStringValue(keyNode, source);
            
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "default") {
                config.defaultValue = extractBoolValue(valueNode, source);
            }
        }
    }
    
    return config;
}

StringConfig TreeInterpreter::parseStringConfig(ts::Node node, std::string& source) {
    StringConfig config;
    
    int childCount = node.getNumNamedChildren();
    
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            
            std::string key = extractStringValue(keyNode, source);
            
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "default") {
                config.defaultValue = extractStringValue(valueNode, source);
            }
        }
    }
    
    return config;
}


EnumConfig TreeInterpreter::parseEnumConfig(ts::Node node, std::string& source) {
    EnumConfig config;
    int childCount = node.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            std::string key = extractStringValue(keyNode, source);
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "choices") {
                config.choices = extractChoicesMap(valueNode, source);
            } else if (key == "default") {
                config.defaultValue = extractStringValue(valueNode, source);
            }
        }
    }
    return config;
}

QuestionAnswerConfig TreeInterpreter::parseQuestionAnswerConfig(ts::Node node, std::string& source) {
    QuestionAnswerConfig config;
    int childCount = node.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            std::string key = extractStringValue(keyNode, source);
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "jsonFormat") {
                config.jsonFormat = extractStringValue(valueNode, source);
            }
        }
    }
    return config;
}

MultipleChoiceConfig TreeInterpreter::parseMultipleChoiceConfig(ts::Node node, std::string& source) {
    MultipleChoiceConfig config;
    int childCount = node.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            std::string key = extractStringValue(keyNode, source);
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "jsonFormat") {
                config.jsonFormat = extractStringValue(valueNode, source);
            }
        }
    }
    return config;
}

JsonConfig TreeInterpreter::parseJsonConfig(ts::Node node, std::string& source) {
    JsonConfig config;
    int childCount = node.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = node.getNamedChild(i);
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            ts::Node valueNode = child.getNamedChild(1);
            std::string key = extractStringValue(keyNode, source);
            if (key == "prompt") {
                config.prompt = extractStringValue(valueNode, source);
            } else if (key == "jsonFormat") {
                config.jsonFormat = extractStringValue(valueNode, source);
            }
        }
    }
    return config;
}

ConfigVariant TreeInterpreter::parseConfigItem(ts::Node itemNode, std::string& source) {
    std::string kind = "";
    
    int childCount = itemNode.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = itemNode.getNamedChild(i);
        if (std::string(child.getType()) == "map_entry" && child.getNumNamedChildren() >= 2) {
            ts::Node keyNode = child.getNamedChild(0);
            std::string key = extractStringValue(keyNode, source);
            
            if (key == "kind") {
                ts::Node valueNode = child.getNamedChild(1);
                kind = extractStringValue(valueNode, source);
                break;
            }
        }
    }
    
    if (kind == "integer") {
        return parseIntegerConfig(itemNode, source);
    } else if (kind == "boolean") {
        return parseBooleanConfig(itemNode, source);
    } else if (kind == "string") {
        return parseStringConfig(itemNode, source);
    } else if (kind == "enum") {
        return parseEnumConfig(itemNode, source);
    } else if (kind == "question-answer") {
        return parseQuestionAnswerConfig(itemNode, source);
    } else if (kind == "multiple-choice") {
        return parseMultipleChoiceConfig(itemNode, source);
    } else if (kind == "json") {
        return parseJsonConfig(itemNode, source);
    } else {
        std::cerr << "Warning: Unknown config kind '" << kind << "', defaulting to string" << std::endl;
        return StringConfig();
    }
}

//The original parseSetupSection did not seem to work at all, so I reworked it to at least handle "rounds"
void TreeInterpreter::parseSetupSection(GameSpecification& specs, ts::Node setupNode, std::string& source) {
    if (setupNode.isNull()) {
        return;
    }
    ts::Node identifier = setupNode.getNamedChild(0);
    if(lexicalLeafRetrieval(identifier, source_code) == "rounds"){
        specs.setupConfigOrder.emplace_back("rounds");
        ts::Node rangeNode = setupNode.getNamedChild(2);
        ts::Node promptNode = setupNode.getNamedChild(1);
        auto range = extractRangeTuple(rangeNode, source_code);
        auto prompt = extractStringValue(promptNode, source_code);
        IntegerConfig config;
        config.rangeMin = range.first;
        config.rangeMax = range.second;
        config.prompt = prompt;
        specs.setupConfigs["rounds"] = config;
    }
}

//parseConfiguration parses the configuration portion of the game spec file
void TreeInterpreter::parseConfiguration(ts::Node root_node) {
    ts::Node configNode = root_node.getChildByFieldName("configuration");

    ts::Node nameNode = configNode.getNamedChild(0);
    if (!nameNode.isNull()) {
        game_spec.name = extractStringValue(nameNode, source_code);
    }
    
    ts::Node playerRangeNode = configNode.getNamedChild(1);
    if (!playerRangeNode.isNull()) {
        game_spec.player_range = extractRangeTuple(playerRangeNode, source_code);
    }
    
    ts::Node audienceNode = configNode.getNamedChild(2);
    if (!audienceNode.isNull()) {
        game_spec.audience = extractBoolValue(audienceNode, source_code);
    }
    
    ts::Node setupNode = configNode.getNamedChild(3);
    if (!setupNode.isNull()) {
        parseSetupSection(game_spec, setupNode, source_code);
    }
}

std::string TreeInterpreter::getGameSpecPath(std::string filename){
    int length = 0;
    int dirname_length = 0;

    length = wai_getExecutablePath(nullptr, 0, &dirname_length);
    if (length <= 0) {
        // std::cout << "[TreeInterpreter][ERROR] wai_getExecutablePath returned <= 0\n";
        return "";
    }

    std::vector<char> path(static_cast<size_t>(length) + 1, '\0');
    dirname_length = 0;
    int written = wai_getExecutablePath(path.data(), length + 1, &dirname_length);

    if (written >= 0 && written <= length)
        path[written] = '\0';
    else
        path.back() = '\0';

    if (dirname_length < 0) dirname_length = 0;
    if (dirname_length > written) dirname_length = written;

    std::string exePath(path.data());
    std::string dirPart(path.data(), path.data() + dirname_length);

    // std::cout << "[TreeInterpreter] full executable path = " << exePath << "\n";

    std::string base = exePath;
    size_t pos = base.rfind("/bin/");
    if (pos == std::string::npos) {
        if (base.size() >= 4 && base.compare(base.size()-4, 4, "/bin") == 0) {
            pos = base.size() - 4;
        }
    }

    if (pos != std::string::npos) {
        base = base.substr(0, pos + 4);
    } else {
        base = dirPart.empty() ? exePath : dirPart;
    }

    std::string out = base + "/resources/specs/" + filename;
    // std::cout << "[TreeInterpreter] resolved spec path = " << out << "\n";
    return out;
}

TreeInterpreter::TreeInterpreter() {};

ts::Tree TreeInterpreter::parseGameSpec(std::string &path)
{
    std::ifstream ifile{path};
    ts::Language language = tree_sitter_socialgaming();
    ts::Parser parser{language};
    if (ifile)
    {
        std::string sourcecode{""};
        std::string text{""};
        while (std::getline(ifile, text))
        {
            sourcecode = sourcecode + text;
        }
        ts::Tree tree = parser.parseString(sourcecode);
        source_code = sourcecode;
        ifile.close();
        return tree;
    }
    else
    {
        std::string sourcecode{""};
        ts::Tree tree = parser.parseString(sourcecode);
        ifile.close();
        return tree;
    }
}


std::vector<std::string_view> TreeInterpreter::nodesToTypes(std::vector<ts::Node> &list)
{
    auto corresponding_types = list | std::views::transform([](ts::Node node)
                                                            { return node.getType(); });
    auto return_list = corresponding_types | std::ranges::to<std::vector<std::string_view>>();
    return return_list;
}



std::vector<std::string> TreeInterpreter::nodesToLex(std::vector<ts::Node> &list)
{
    std::vector<std::string> newlist;
    newlist.reserve(list.size());
    for(size_t i = 0; i < list.size(); i++){
        newlist.emplace_back(lexicalLeafRetrieval(list[i], source_code));
    }
    return newlist;
}

std::vector<ts::Node> getChildrenNodes(ts::Node parent){
    std::vector<ts::Node> children_nodes;
    children_nodes.reserve(parent.getNumNamedChildren());

    for(size_t i = 0; i < parent.getNumNamedChildren(); i++){
        children_nodes.emplace_back(parent.getNamedChild(i));
    }
    return children_nodes;
}   

std::vector<ts::Node> getUnnamedChildrenNodes(ts::Node parent){
    std::vector<ts::Node> children_nodes;
    children_nodes.reserve(parent.getNumChildren());

    for(size_t i = 0; i < parent.getNumChildren(); i++){
        children_nodes.emplace_back(parent.getChild(i));
    }
    return children_nodes;
}  

//expression handlers
// Expression

ArgumentList
TreeInterpreter::handleArgumentList(ts::Node parent){
    ArgumentList expression;
    if(parent.getNumNamedChildren() == 0){
        expression.empty = true;
        return expression;
    }
    // std::cout << parent.getChildByFieldName("expression_list").getNumNamedChildren() << std::endl;
    std::vector<ts::Node> children = getChildrenNodes(parent.getNamedChild(0));
    expression.empty = false;
    std::vector<std::shared_ptr<Expression>>& args = expression.base_expr;
    for(auto child : children){
        Expression arg = buildExpression(child);
        args.emplace_back(std::make_shared<Expression>(arg));
    }
    return expression;
}



ExpressionType
TreeInterpreter::handleNumber(ts::Node parent){
    ts::Node child = parent.getNamedChild(0);
    Number expression = std::stoi(lexicalLeafRetrieval(child, source_code)); //string to int
    return expression;
}

ExpressionType 
TreeInterpreter::handleBoolean(ts::Node parent){
    ts::Node child = parent.getNamedChild(0);
    Boolean expression = lexicalLeafRetrieval(child.getChild(0), source_code) == "true" ? true : false; 
    return expression;
}

ExpressionType
TreeInterpreter::handleCompoundExpression(ts::Node parent){
    std::vector<ts::Node> children = getChildrenNodes(parent);
    assert(children.size() > 1);

    
    CompoundExpression expression;
    std::vector<IdentifierExpression> exprs = handleHelperCompoundExpression(parent);
    expression.exprs = exprs;
    return expression;
}

std::vector<IdentifierExpression> 
TreeInterpreter::handleHelperCompoundExpression(ts::Node expressionNode){
    if(expressionNode.getNumNamedChildren() == 1){
        std::vector<IdentifierExpression> list;
        ExpressionType newExpression = handleIdentifierExpression(expressionNode);
        IdentifierExpression newIdentifierExpression = std::get<IdentifierExpression>(newExpression);
        list.emplace_back(newIdentifierExpression);
        return list;
    }

    auto list = handleHelperCompoundExpression(expressionNode.getNamedChild(0));
    IdentifierExpression newIdentifierExpression = lexicalLeafRetrieval(expressionNode.getNamedChild(1), source_code);
    list.emplace_back(newIdentifierExpression);
    return list;
}

/* e.g. of CallExpression: winners.dogs.size(2, listname) */
ExpressionType 
TreeInterpreter::handleCallExpression(ts::Node parent){
    std::vector<ts::Node> children = getChildrenNodes(parent);
    assert(children.size() == 3);
    CallingExpression expression;


    Expression base_expr = buildExpression(children[0]);
    BuiltIn method_name = lexicalLeafRetrieval(children[1], source_code);
    ArgumentList arg_list = handleArgumentList(children[2]);

    expression.base_expr = std::make_shared<Expression>(base_expr);
    expression.method_name = method_name;
    expression.list = arg_list;
    return expression;
}

ExpressionType 
TreeInterpreter::handleIdentifierExpression(ts::Node parent){
    std::vector<ts::Node> children = getChildrenNodes(parent);
    assert(children.size() == 1);
    IdentifierExpression expression = lexicalLeafRetrieval(children[0], source_code);
    return expression;
}

/* e.g. of BooleanExpression: expr1 || expr2 */
ExpressionType 
TreeInterpreter::handleBooleanExpression(ts::Node parent){
    std::vector<ts::Node> children = getUnnamedChildrenNodes(parent);
    assert(children.size() == 3);
    BooleanExpression expression;
    expression.lefthand = std::make_shared<Expression>(buildExpression(children[0]));
    expression.righthand = std::make_shared<Expression>(buildExpression(children[2]));
    expression._operator = lexicalLeafRetrieval(children[1], source_code);
    return expression;
}

/* e.g. of BooleanExpression: expr1 + expr2 */
ExpressionType 
TreeInterpreter::handleMathExpression(ts::Node parent){
    std::vector<ts::Node> children = getUnnamedChildrenNodes(parent);
    assert(children.size() == 3);
    MathExpression expression;
    expression.lefthand = std::make_shared<Expression>(buildExpression(children[0]));
    expression.righthand = std::make_shared<Expression>(buildExpression(children[2]));
    expression._operator = lexicalLeafRetrieval(children[1], source_code);
    return expression;
}

ExpressionType 
TreeInterpreter::handleNegatedExpression(ts::Node parent){
    std::vector<ts::Node> children = getChildrenNodes(parent);
    assert(children.size() == 1);
    NegatedExpression expression;
    Expression base = buildExpression(children[0]);
    expression.base = std::make_shared<Expression>(base);
    return expression;
}



void TreeInterpreter::processStringSegments(ts::Node repeatNode, std::ostringstream& oss, 
                              std::vector<std::pair<size_t, std::string>>& interpolations,
                              size_t& currentPosition) {
        int childCount = repeatNode.getNumNamedChildren();
    
    for (int i = 0; i < childCount; i++) {
        ts::Node child = repeatNode.getNamedChild(i);
        std::string_view childType = child.getType();
        
        if (childType == "string_text") {
            // Plain text. No interpolation
            std::string text = lexicalLeafRetrieval(child, source_code);
            oss << text;
            currentPosition += text.length();
        }
        else if (childType == "string_interpolation") {
            // Interpolation: { expression }
            ts::Node exprNode = findChildByNodeType(child, "expression");
            
            if (!exprNode.isNull()) {
                std::string identifier = lexicalLeafRetrieval(exprNode, source_code);
                
                interpolations.push_back({currentPosition, identifier});
                
                oss << "{" << identifier << "}";
                currentPosition += identifier.length() + 2;
            }
        }
        else if (childType == "quoted_string_repeat1") {
            // Nested quoted_string_repeat1
            processStringSegments(child, oss, interpolations, currentPosition);
        }
    }
}

ExpressionType 
TreeInterpreter::handleStringLiteralExpression(ts::Node parent) {
    StringLiteralExpression expression;
    
    std::string_view nodeType = parent.getType();
    
    if (nodeType != "quoted_string") {
        std::string rawText = lexicalLeafRetrieval(parent, source_code);
        expression.rawText = rawText;
        return expression;
    }

     // Check if there's a direct string_text child
    ts::Node stringTextNode = findChildByNodeType(parent, "string_text");
    if (!stringTextNode.isNull()) {
        // Simple string without interpolation - just has string_text directly
        std::string text = lexicalLeafRetrieval(stringTextNode, source_code);
        expression.rawText = text;
        // No interpolations
        return expression;
    }
    
    // Navigate to quoted_string_repeat1
    ts::Node repeatNode = findChildByNodeType(parent, "quoted_string_repeat1");
    
    if (repeatNode.isNull()) {
        expression.rawText = "";
        return expression;
    }
    
    // Process each child of quoted_string_repeat1
    std::ostringstream fullText;
    size_t currentPosition = 0;
    
    int childCount = repeatNode.getNumNamedChildren();
    for (int i = 0; i < childCount; i++) {
        ts::Node child = repeatNode.getNamedChild(i);
        std::string_view childType = child.getType();
        
        if (childType == "string_text") {
            std::string text = lexicalLeafRetrieval(child, source_code);
            fullText << text;
            currentPosition += text.length();
        }
        else if (childType == "string_interpolation") {
            // Extract expression from string_interpolation node
            ts::Node exprNode = findChildByNodeType(child, "expression");
            
            if (!exprNode.isNull()) {
                std::string identifier = lexicalLeafRetrieval(exprNode, source_code);
                
                expression.interpolations.push_back({currentPosition, identifier});
                
                fullText << "{" << identifier << "}";
                currentPosition += identifier.length() + 2;
            }
        }
    }
    
    expression.rawText = fullText.str();
    return expression;
}

ExprType TreeInterpreter::getExpressionType(ts::Node expressionNode){
    std::vector<ts::Node> children = getChildrenNodes(expressionNode);
    std::vector<ts::Node> childrenV2 = getUnnamedChildrenNodes(expressionNode);
    std::vector<std::string_view> expressionNodeComposition = nodesToTypes(children);
    std::vector<std::string_view> expressionNodeCompositionV2 = nodesToTypes(childrenV2);

    std::vector<std::string_view> callingExprComposition = {"expression", "builtin", "argument_list"};
    std::vector<std::string_view> identifierExprComposition = {"identifier"};
    std::vector<std::string_view> compoundExprComposition = {"expression", "identifier"};
    std::vector<std::string_view> stringLiteralExprComposition = {"quoted_string"};
    std::vector<std::string_view> numLiteralComposition = {"number"};
    std::vector<std::string_view> booleanLiteralComposition = {"boolean"};
    std::vector<std::string_view> equalityComposition = {"expression", "=", "expression"};
    std::vector<std::string_view> orComposition = {"expression", "||", "expression"};
    std::vector<std::string_view> negatedExprComposition = {"!", "expression"};
    std::vector<std::string_view> additionExprComposition = {"expression", "+", "expression"};
    if(expressionNodeCompositionV2 == booleanLiteralComposition){
        return BOOL;
    }
    else if(expressionNodeCompositionV2 == negatedExprComposition){
        return NEGATED;
    }else if(expressionNodeCompositionV2 == orComposition){
        return OR;
    }
    else if(expressionNodeCompositionV2 == additionExprComposition){
        return ADD;
    }
    else if(expressionNodeCompositionV2 == equalityComposition){
        return EQUALITY;
    }
    else if(expressionNodeComposition == callingExprComposition){
        return CALLING_EXPR;
    }
    else if(expressionNodeComposition == callingExprComposition){
        return CALLING_EXPR;
    }
    else if(expressionNodeComposition == identifierExprComposition){
        return IDENTIFIER_EXPR;
    }
    else if(expressionNodeComposition == compoundExprComposition){
        return COMPOUND_EXPR;
    }else if(expressionNodeComposition == stringLiteralExprComposition){
        return STRING_LITERAL_EXPR;
    }
    else if(expressionNodeComposition == numLiteralComposition)
        return NUMBER;
    else{
        return NONE;
    }
}

ExpressionType TreeInterpreter::handleExpressionType(ExprType exprType, ts::Node expressionNode){
    // std::vector<ts::Node> children = getChildrenNodes(expressionNode);
    // std::vector<ts::Node> childrenV2 = getUnnamedChildrenNodes(expressionNode);
    switch (exprType)
    {
        case CALLING_EXPR:
            return handleCallExpression(expressionNode);
            break;
        case IDENTIFIER_EXPR:
            return handleIdentifierExpression(expressionNode);
            break;
        case COMPOUND_EXPR:
            return handleCompoundExpression(expressionNode);
            break;
        case NUMBER:
            return handleNumber(expressionNode);
            break;
        case EQUALITY:
            return handleBooleanExpression(expressionNode);
            break;
        case OR:
            return handleBooleanExpression(expressionNode);
            break;
        case NEGATED:
            return handleNegatedExpression(expressionNode);
            break;
        case ADD:
            return handleMathExpression(expressionNode);
            break;
        case BOOL:
            return handleBoolean(expressionNode);
            break;
        case STRING_LITERAL_EXPR:
            return handleStringLiteralExpression(expressionNode);
            break;
        default:
            return std::monostate();
            break;
    }
}

Expression TreeInterpreter::buildExpression(ts::Node expressionNode){
   ExprType expressionType = getExpressionType(expressionNode);
   Expression expression = handleExpressionType(expressionType, expressionNode);
   return expression;
}


void TreeInterpreter::showExpression(ts::Node expr_node){
    std::vector<ts::Node> children = getUnnamedChildrenNodes(expr_node);
    std::vector<std::string> corresponding_names = nodesToLex(children);
    std::vector<std::string_view> corresponding_types = nodesToTypes(children);
    for(size_t i = 0; i < children.size(); i++){
        // std::cout << corresponding_names[i] << " : " << corresponding_types[i] << std::endl;
    }
}

// helper to safely extract child fields by name
ts::Node getChildField(ts::Node parent, const std::string& fieldName) {
    return parent.getChildByFieldName(fieldName);
}

RuleStructure TreeInterpreter::parseMessage(ts::Node parent_node) {
    ts::Node playersNode = parent_node.getChildByFieldName("players");
    ts::Node contentNode = parent_node.getChildByFieldName("content");

    RuleStructure rule { MessageRule{} };
    
    //hHandle "players" (can be 'all' or expression)
    std::string playerText = extractStringValue(playersNode, source_code);
    if (playerText == "all") {
        std::get<MessageRule>(rule.data).target = "all";
    } else {
        std::get<MessageRule>(rule.data).target = buildExpression(playersNode);
    }

    std::get<MessageRule>(rule.data).content = buildExpression(contentNode);
    return rule;
}

RuleStructure TreeInterpreter::parseInput(ts::Node parent_node) {
    std::string_view parent_type = parent_node.getType();
    if (parent_type == "input_choice") {
        RuleStructure rule { InputChoiceRule{} };
        
        std::get<InputChoiceRule>(rule.data).player = extractStringValue(parent_node.getChildByFieldName("player"), source_code);
        std::get<InputChoiceRule>(rule.data).targetVar = extractStringValue(parent_node.getChildByFieldName("target"), source_code);
        
        std::get<InputChoiceRule>(rule.data).prompt = buildExpression(parent_node.getChildByFieldName("prompt"));
        std::get<InputChoiceRule>(rule.data).choices = buildExpression(parent_node.getChildByFieldName("choices"));
        
        ts::Node timeoutNode = parent_node.getChildByFieldName("timeout");
        if (!timeoutNode.isNull()) {
            std::get<InputChoiceRule>(rule.data).timeout = buildExpression(timeoutNode);
        }
        return rule;
    }
    else if (parent_type == "input_text") {
        RuleStructure rule { InputTextRule{} };
        std::get<InputTextRule>(rule.data).player = extractStringValue(parent_node.getChildByFieldName("player"), source_code);
        std::get<InputTextRule>(rule.data).targetVar = extractStringValue(parent_node.getChildByFieldName("target"), source_code);
        std::get<InputTextRule>(rule.data).prompt = buildExpression(parent_node.getChildByFieldName("prompt"));
        
        ts::Node timeoutNode = parent_node.getChildByFieldName("timeout");
        if (!timeoutNode.isNull()) {
            std::get<InputTextRule>(rule.data).timeout = buildExpression(timeoutNode);
        }
        return rule;
    }
    else if (parent_type == "input_range") {
        RuleStructure rule { InputRangeRule{} };
        std::get<InputRangeRule>(rule.data).player = extractStringValue(parent_node.getChildByFieldName("player"), source_code);
        std::get<InputRangeRule>(rule.data).targetVar = extractStringValue(parent_node.getChildByFieldName("target"), source_code);
        std::get<InputRangeRule>(rule.data).prompt = buildExpression(parent_node.getChildByFieldName("prompt"));
        
        ts::Node rangeNode = parent_node.getChildByFieldName("range");
        std::get<InputRangeRule>(rule.data).range = extractRangeTuple(rangeNode, source_code);

        ts::Node timeoutNode = parent_node.getChildByFieldName("timeout");
        if (!timeoutNode.isNull()) {
            std::get<InputRangeRule>(rule.data).timeout = buildExpression(timeoutNode);
        }
        return rule;
    }
    else if (parent_type == "input_vote") {
        RuleStructure rule { InputVoteRule{} };
        
        ts::Node playersNode = parent_node.getChildByFieldName("players");
        std::string playerText = extractStringValue(playersNode, source_code);
        if (playerText == "all") {
            std::get<InputVoteRule>(rule.data).players = "all";
        } else {
            std::get<InputVoteRule>(rule.data).players = buildExpression(playersNode);
        }

        std::get<InputVoteRule>(rule.data).targetVar = extractStringValue(parent_node.getChildByFieldName("target"), source_code);
        std::get<InputVoteRule>(rule.data).prompt = buildExpression(parent_node.getChildByFieldName("prompt"));
        std::get<InputVoteRule>(rule.data).choices = buildExpression(parent_node.getChildByFieldName("choices"));

        ts::Node timeoutNode = parent_node.getChildByFieldName("timeout");
        if (!timeoutNode.isNull()) {
            std::get<InputVoteRule>(rule.data).timeout = buildExpression(timeoutNode);
        }
        return rule;
    }
    
    return RuleStructure{std::monostate()};
}

// RuleStructure TreeInterpreter::handleForEach(ts::Node parent_node, 
//                                              std::vector<ts::Node> children_nodes) {
//     assert(children_nodes.size() == 3);
//     std::string expression = 
//         lexicalLeafRetrieval(children_nodes[forExpressionChildID], source_code);
//         // TODO: Ensure this works and the string doesn't have to be utilized further
//     std::string identifier = 
//         lexicalLeafRetrieval(children_nodes[forIdentifierChildID], source_code);
    
//     // Create rules executed within the ForEach loop
//     std::vector<std::shared_ptr<RuleStructure>> rules = 
//         parseControlStructuresBody(children_nodes[forRulesChildID]);

//     RuleStructure structure{ControlStructs::ForEach{expression, identifier, rules}};
//     return structure;
// }


RuleStructure TreeInterpreter::handleForEach(ts::Node parent_node, std::vector<ts::Node> children_nodes) {
    assert(children_nodes.size() == 3);
    // std::string expression = 
    //     lexicalLeafRetrieval(children_nodes[forExpressionChildID], source_code);
    Expression expression = buildExpression(children_nodes[forExpressionChildID]);
        // TODO: Ensure this works and the string doesn't have to be utilized further
    std::string identifier = 
        lexicalLeafRetrieval(children_nodes[forIdentifierChildID], source_code);
    
    // Create rules executed within the ForEach loop
    std::vector<std::shared_ptr<RuleStructure>> rules = 
        parseControlStructuresBody(children_nodes[forRulesChildID]);

    RuleStructure structure{ControlStructs::ForEach{expression, identifier, rules}};
    return structure;
}

RuleStructure 
TreeInterpreter::handleMatch(ts::Node parent_node, 
                             std::vector<ts::Node> children_nodes) {

    Expression expr = buildExpression(children_nodes[matchEntryExpressionChildID]);
    std::shared_ptr<Expression> sharedExpr = std::make_shared<Expression>(expr);
    
    std::vector<MatchPair> candidates;
    for (size_t i = 1; i < children_nodes.size(); i++) {
        std::vector<MatchPair> newCandidates = 
            parseMatchCandidates(children_nodes[i]);
        
        candidates.insert(candidates.end(), newCandidates.begin(), newCandidates.end());
    }
    
    RuleStructure structure{ControlStructs::Match{sharedExpr, candidates}};
    return structure;
}

RuleStructure TreeInterpreter::handleLoop(ts::Node parent_node, 
                                          std::vector<ts::Node> children_nodes) {
    assert(children_nodes.size() == 2);

    std::shared_ptr<Expression> loopCondition = 
        std::make_shared<Expression>(buildExpression(children_nodes[whileExpressionChildID]));

    std::vector<std::shared_ptr<RuleStructure>> rules = 
        parseLoopBody(children_nodes[whileRulesChildID]);
    RuleStructure structure{ControlStructs::Loop{loopCondition, rules}};
    return structure;
}

RuleStructure TreeInterpreter::handleParallelForEach(ts::Node parent_node, 
                                                     std::vector<ts::Node> children_nodes) {
    assert(children_nodes.size() == 3);

    std::string expression = 
        lexicalLeafRetrieval(children_nodes[forExpressionChildID], source_code);
    std::string identifier = 
        lexicalLeafRetrieval(children_nodes[forIdentifierChildID], source_code);

    ParallelRules rules = parseParallelBody(children_nodes[forRulesChildID]);
    RuleStructure structure {ControlStructs::ParallelForEach{expression, identifier, rules}};
    return structure;
}

QualifiedIdentifier 
TreeInterpreter::handleQualifiedIdentifier(ts::Node node){
    interactWithTree(node);
    if(node.getNumChildren() == 0){
        QualifiedIdentifier identifier;
        identifier.emplace_back(lexicalLeafRetrieval(node, source_code));
        return identifier;
    }
    ts::Node child = node.getNamedChild(1);
    QualifiedIdentifier identifier = handleQualifiedIdentifier(node.getNamedChild(0));
    std::string newChild = lexicalLeafRetrieval(child, source_code);
    if(newChild != ".")
        identifier.emplace_back(newChild);
    return identifier;
}

RuleStructure TreeInterpreter::handleAssignmentRule(ts::Node parent_node,
std::vector<ts::Node> children_nodes){
    ts::Node child = parent_node.getChild(0);
    interactWithTree(parent_node);
    ts::Node leftChild = parent_node.getNamedChild(0);
    ts::Node rightChild = parent_node.getNamedChild(1);

    QualifiedIdentifier identifier = handleQualifiedIdentifier(leftChild);
    Expression expression = buildExpression(rightChild);
    // std::cout << "EXPR: " << expression.type.index() << std::endl;
    AssignmentRule assignmentRule{identifier, expression};
    RuleStructure rule;
    rule.data = assignmentRule;
    return rule;
}


RuleStructure TreeInterpreter::handleRuleTypes(ts::Node parent_node, 
                                               std::vector<ts::Node> children_nodes) {
    std::string_view parent_type = parent_node.getType();

    if (parent_type == "message") {
        return parseMessage(parent_node);
    } else if (parent_type.starts_with("input_")) { 
        return parseInput(parent_node);
    } else if (parent_type == "for") {
        return handleForEach(parent_node, children_nodes);
    } else if (parent_type == "match") {
        return handleMatch(parent_node, children_nodes);
    } else if (parent_type == "while") {
        return handleLoop(parent_node, children_nodes);
    } else if (parent_type == "parallel_for") {
        return handleParallelForEach(parent_node, children_nodes);
    }else if (parent_type == "assignment") {
        return handleAssignmentRule(parent_node, children_nodes);
    }
    else if (parent_type == "extend") {
        // extend <named list> with <list expression>
        assert(children_nodes.size() >= 2);
        
        std::string listName = lexicalLeafRetrieval(children_nodes[0], source_code);
        Expression listExpr = buildExpression(children_nodes[1]); 
        
        return RuleStructure(Extend(listName, listExpr));
    }
    else if (parent_type == "discard") {
        // discard <integer expression> from <named list>
        assert(children_nodes.size() >= 2);
        
        std::string listName = lexicalLeafRetrieval(children_nodes[1], source_code);
        Expression listExpr = buildExpression(children_nodes[0]);
        
        return RuleStructure(Discard(listName, listExpr));
    }
    
    // std::cout << "RuleType not implemented: " << parent_type << ". returning monostate from handleRuleTypes\n";
    RuleStructure rs{std::monostate()};
    return rs;
}

RuleStructure TreeInterpreter::InterpretRules(ts::Node node, bool isRule) {
    if(node.getType() == "rule"){
        // std::cout<< "rule found!" << std::endl;
        return InterpretRules(node.getNamedChild(0), true);
    }
    else if(isRule){
        std::vector<ts::Node> children_nodes = getChildrenNodes(node);
        RuleStructure rs = handleRuleTypes(node, children_nodes);
        return rs;
    }
    else{
        RuleStructure rs{std::monostate()};
        return rs;
    }
}


GameSpecification TreeInterpreter::createSpecification(std::string filename)
{
    std::string newpath = getGameSpecPath(filename);
    ts::Tree tree = parseGameSpec(newpath);
    ts::Node node = tree.getRootNode();
    auto treestring = node.getSExpr();
    setRockPaperScissorsSpecificationProperties(node);
    return game_spec;
}


void TreeInterpreter::setRockPaperScissorsSpecificationProperties(ts::Node root_node)
{
    game_spec.constants = parseConstants(root_node);
    game_spec.variables = parseVariables(root_node);
    game_spec.perPlayer = parsePerPlayer(root_node);
    game_spec.perAudience = parsePerAudience(root_node);
    game_spec.rules = parseRules(root_node);
    parseConfiguration(root_node); /*This alone handle name, player_range, audience, and setup in configuration*/
}


std::vector<RuleStructure> TreeInterpreter::parseRules(ts::Node root_node){
    ts::Node rulesNode = root_node.getChildByFieldName("rules").getNamedChild(0);
    std::vector<RuleStructure> rules;
    rules.reserve(rulesNode.getNumNamedChildren());
    for(size_t i = 0; i < rulesNode.getNumNamedChildren(); i++){
        RuleStructure newRule = InterpretRules(rulesNode.getNamedChild(i), false);
        rules.emplace_back(newRule);
    }
    return rules;
}

std::vector<std::shared_ptr<RuleStructure>>
TreeInterpreter::parseControlStructuresBody(ts::Node bodyNode) {
    std::vector<std::shared_ptr<RuleStructure>> rules;

    for (size_t i = 0; i < bodyNode.getNumNamedChildren(); i++) {
        ts::Node child = bodyNode.getNamedChild(i);

        if (child.getType() == "rule") {
            // Handle a rule and add it to rules
            RuleStructure newRule = InterpretRules(child, false);
            rules.push_back(std::make_shared<RuleStructure>(newRule));

        } else {
            // Body_repeates handling; call this funciton and append the returned variable to rules
            std::vector<std::shared_ptr<RuleStructure>> subRules = 
                parseControlStructuresBody(child);
            rules.insert(rules.end(), subRules.begin(), subRules.end());
        }

    }

    return rules;
}

std::vector<MatchPair>
TreeInterpreter::parseMatchCandidates(ts::Node matchEntryNode) {
    std::vector<MatchPair> resultingCandidates;

    if (matchEntryNode.getType() == "match_entry") {
        Expression expr = 
            buildExpression(matchEntryNode.getNamedChild(matchEntryExpressionChildID));
        std::shared_ptr<Expression> sharedExpr = std::make_shared<Expression>(expr);

        std::vector<std::shared_ptr<RuleStructure>> rules = 
            parseControlStructuresBody(matchEntryNode.getNamedChild(matchEntryCandidatesChildID));

        resultingCandidates.push_back(std::make_pair(sharedExpr, rules));
    } else {
        // Children can be match entries; call this function again with them ...
        std::vector<MatchPair> candidates = 
            parseMatchCandidates(matchEntryNode);
        // ... and add them to the list of candidates
        resultingCandidates.insert(resultingCandidates.end(), candidates.begin(), candidates.end());
    }

    return resultingCandidates;
}

std::vector<std::shared_ptr<RuleStructure>>
TreeInterpreter::parseLoopBody(ts::Node bodyNode) {
    std::vector<std::shared_ptr<RuleStructure>> rules;

    for (size_t i = 0; i < bodyNode.getNumNamedChildren(); i++) {
        ts::Node child = bodyNode.getNamedChild(i);

        RuleStructure newRule;
        if (child.getType() == "rule") {
            newRule = InterpretRules(child, false);
        } else {

            // Assume similar structure as in ForEach body
            std::vector<std::shared_ptr<RuleStructure>> subRules = 
                parseLoopBody(child);
            rules.insert(rules.end(), subRules.begin(), subRules.end());

        }
        rules.push_back(std::make_shared<RuleStructure>(newRule));
    }

    return rules;
}

ParallelRules
TreeInterpreter::parseParallelBody(ts::Node bodyNode) {
    ParallelRules rules;

    for (size_t i = 0; i < bodyNode.getNumNamedChildren(); i++) {
        ts::Node child = bodyNode.getNamedChild(i);

        if (child.getType() == "rule") {

            // Handle a rule and add it to the rules
            RuleStructure newRule = InterpretRules(child, false);
            std::shared_ptr<RuleStructure> sharedRule = std::make_shared<RuleStructure>(newRule);

            bool blocking = false;
            if (child.getNamedChild(0).getType().starts_with("input_")) {
                // Blocking call found!
                blocking = true;
            }

            ParallelRule newParallelRule = std::make_pair(sharedRule, blocking);
            rules.push_back(newParallelRule);

        } else {
            ParallelRules subRules = parseParallelBody(child);
            rules.insert(rules.end(), subRules.begin(), subRules.end());
        }
    }

    return rules;
}

ValueTypeWrapper TreeInterpreter::parseConstants(ts::Node root_node){
    //when retrieving values for parts of our core data model, walking the AST is a must
    ts::Node constantsNode = findChildByNodeType(root_node, "constants");
    if (constantsNode.isNull()) {
    ValueType emptyMap = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
    return ValueTypeWrapper(emptyMap);
    }
    ValueTypeWrapper constants = WalkTreeFromStartingNode(constantsNode); 
    return(constants);
}

ValueTypeWrapper TreeInterpreter::parseVariables(ts::Node root_node) {
    ts::Node varNode = findChildByNodeType(root_node, "variables");
    if (varNode.isNull()) {
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
        return ValueTypeWrapper(vt);
    }
    return WalkTreeFromStartingNode(varNode);
}

ValueTypeWrapper TreeInterpreter::parsePerPlayer(ts::Node root_node) {
    ts::Node perPlayerNode = findChildByNodeType(root_node, "per_player");
    if (perPlayerNode.isNull()) {
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
        return ValueTypeWrapper(vt);
    }
    return WalkTreeFromStartingNode(perPlayerNode);
}

ValueTypeWrapper TreeInterpreter::parsePerAudience(ts::Node root_node) {
    ts::Node perAudienceNode = findChildByNodeType(root_node, "per_audience");
    if (perAudienceNode.isNull()) {
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
        return ValueTypeWrapper(vt);
    }
    return WalkTreeFromStartingNode(perAudienceNode);
}


void 
TreeInterpreter::printControlStructureRuleInternals(const std::shared_ptr<RuleStructure> rule, 
                                                    int indentLevel) {

    auto indent = std::string(indentLevel * 2, ' ');

    std::visit([&](auto&& value) {
        using T = std::decay_t<decltype(value)>;

        // Monostate
        if constexpr (std::is_same_v<T, std::monostate>) {
            // std::cout << indent << "Unimplemented\n";
            return;
        }

        // ForEach
        else if constexpr (std::is_same_v<T, ControlStructs::ForEach>) {
            for (auto& inner : value.ruleList_) {
                printControlStructureRuleInternals(inner, indentLevel + 2);
            }

            // std::cout << indent << "  }\n";
        }

        // Match
        else if constexpr (std::is_same_v<T, ControlStructs::Match>) {
            // std::cout << indent << "Match:\n"
            //           << indent << "  expression = ";
            printExpression(value.expression_);
            // std::cout << "\n"
            //           << indent << "  candidates = [\n";

            for (const auto& [candidateExp, candidateRules] : value.candidates_) {
                // std::cout << indent << "    candidate:\n"
                //           << indent << "      expression = ";
                printExpression(candidateExp);
                // std::cout << "\n"
                //           << indent << "      rules = {\n";

                for (auto& r : candidateRules) {
                    printControlStructureRuleInternals(r, indentLevel + 4);
                }

                // std::cout << indent << "      }\n";
            }

            // std::cout << indent << "  ]\n";
        }

        // Loop
        else if constexpr (std::is_same_v<T, ControlStructs::Loop>) {
            // std::cout << indent << "Loop:\n"
            //          << indent << "  loopCondition = ";
            printExpression(value.loopCondition_);
            // std::cout << "\n"
            //          << indent << "  rules = {\n";

            for (auto& r : value.ruleList_) {
                printControlStructureRuleInternals(r, indentLevel + 2);
            }

            // std::cout << indent << "  }\n";
        }

        // ParallelForEach
        else if constexpr (std::is_same_v<T, ControlStructs::ParallelForEach>) {
            // std::cout << indent << "ParallelForEach:\n"
            //           << indent << "  expression = " << value.expression_ << "\n"
            //           << indent << "  identifier = " << value.identifier_ << "\n"
            //           << indent << "  rules = [\n";

            for (const auto& [innerRule, isBlocking] : value.ruleList_) {
                // std::cout << indent << "    (blocking = "
                //           << (isBlocking ? "true" : "false") << ")\n";

                printControlStructureRuleInternals(innerRule, indentLevel + 3);
            }

            // std::cout << indent << "  ]\n";
        }

        // Message
        else if constexpr (std::is_same_v<T, MessageRule>) {
            // std::cout << indent << "Message:\n";
        }

        // InputChoice
        else {
            // std::cout << indent << "InputChoiceRule:\n";
        }

    }, rule->data);
}

void 
TreeInterpreter::printExpression(const SharedExp& expr) {
    if (!expr) {
        // std::cout << "(null expression)";
        return;
    }

    // std::cout << "Expression: " << expr->type.index();
}