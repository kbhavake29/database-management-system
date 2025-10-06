#ifndef RECORD_H
#define RECORD_H

#include <string>
#include <vector>
#include <cstring>
#include <iostream>

/**
 * RecordID - Identifies a record's location
 */
struct RecordID {
    int pageNum;
    int slotNum;
    
    RecordID(int page = -1, int slot = -1) 
        : pageNum(page), slotNum(slot) {}
    
    bool isValid() const {
        return pageNum >= 0 && slotNum >= 0;
    }
    
    bool operator==(const RecordID& other) const {
        return pageNum == other.pageNum && slotNum == other.slotNum;
    }
    
    bool operator!=(const RecordID& other) const {
        return !(*this == other);
    }
};

/**
 * Schema - Defines the structure of records
 */
class Schema {
public:
    enum DataType {
        INT,
        FLOAT,
        STRING
    };
    
    struct Attribute {
        std::string name;
        DataType type;
        int length;  // For strings
        
        Attribute(const std::string& n, DataType t, int len = 0)
            : name(n), type(t), length(len) {}
    };

private:
    std::vector<Attribute> attributes_;
    int recordSize_;
    
    void calculateRecordSize() {
        recordSize_ = 0;
        for (const auto& attr : attributes_) {
            switch (attr.type) {
                case INT:
                    recordSize_ += sizeof(int);
                    break;
                case FLOAT:
                    recordSize_ += sizeof(float);
                    break;
                case STRING:
                    recordSize_ += attr.length;
                    break;
            }
        }
    }

public:
    Schema() : recordSize_(0) {}
    
    void addAttribute(const std::string& name, DataType type, int length = 0) {
        attributes_.emplace_back(name, type, length);
        calculateRecordSize();
    }
    
    int getNumAttributes() const { return attributes_.size(); }
    const Attribute& getAttribute(int index) const { return attributes_[index]; }
    int getRecordSize() const { return recordSize_; }
    
    int getAttributeOffset(int index) const {
        int offset = 0;
        for (int i = 0; i < index; i++) {
            switch (attributes_[i].type) {
                case INT:
                    offset += sizeof(int);
                    break;
                case FLOAT:
                    offset += sizeof(float);
                    break;
                case STRING:
                    offset += attributes_[i].length;
                    break;
            }
        }
        return offset;
    }
};

/**
 * Record - Represents a single record
 */
class Record {
private:
    std::vector<char> data_;
    const Schema* schema_;
    RecordID rid_;

public:
    Record(const Schema* schema) 
        : schema_(schema), rid_(-1, -1) {
        data_.resize(schema_->getRecordSize());
        std::memset(data_.data(), 0, data_.size());
    }
    
    Record(const Schema* schema, const char* rawData, int size)
        : schema_(schema), rid_(-1, -1) {
        data_.resize(schema_->getRecordSize());
        std::memcpy(data_.data(), rawData, std::min(size, (int)data_.size()));
    }
    
    // Get/Set RecordID
    const RecordID& getRID() const { return rid_; }
    void setRID(const RecordID& rid) { rid_ = rid; }
    
    // Get raw data
    const char* getData() const { return data_.data(); }
    char* getData() { return data_.data(); }
    int getSize() const { return data_.size(); }
    
    // Set integer attribute
    void setInt(int attrIndex, int value) {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::INT) {
            throw std::runtime_error("Attribute is not INT type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        std::memcpy(data_.data() + offset, &value, sizeof(int));
    }
    
    // Get integer attribute
    int getInt(int attrIndex) const {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::INT) {
            throw std::runtime_error("Attribute is not INT type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        int value;
        std::memcpy(&value, data_.data() + offset, sizeof(int));
        return value;
    }
    
    // Set float attribute
    void setFloat(int attrIndex, float value) {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::FLOAT) {
            throw std::runtime_error("Attribute is not FLOAT type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        std::memcpy(data_.data() + offset, &value, sizeof(float));
    }
    
    // Get float attribute
    float getFloat(int attrIndex) const {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::FLOAT) {
            throw std::runtime_error("Attribute is not FLOAT type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        float value;
        std::memcpy(&value, data_.data() + offset, sizeof(float));
        return value;
    }
    
    // Set string attribute
    void setString(int attrIndex, const std::string& value) {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::STRING) {
            throw std::runtime_error("Attribute is not STRING type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        int len = std::min((int)value.length(), attr.length - 1);
        std::memcpy(data_.data() + offset, value.c_str(), len);
        data_[offset + len] = '\0';  // Null terminate
    }
    
    // Get string attribute
    std::string getString(int attrIndex) const {
        const auto& attr = schema_->getAttribute(attrIndex);
        if (attr.type != Schema::STRING) {
            throw std::runtime_error("Attribute is not STRING type");
        }
        int offset = schema_->getAttributeOffset(attrIndex);
        return std::string(data_.data() + offset);
    }
    
    // Print record
    void print() const {
        std::cout << "Record (Page: " << rid_.pageNum 
                  << ", Slot: " << rid_.slotNum << "): ";
        for (int i = 0; i < schema_->getNumAttributes(); i++) {
            const auto& attr = schema_->getAttribute(i);
            std::cout << attr.name << "=";
            
            switch (attr.type) {
                case Schema::INT:
                    std::cout << getInt(i);
                    break;
                case Schema::FLOAT:
                    std::cout << getFloat(i);
                    break;
                case Schema::STRING:
                    std::cout << "\"" << getString(i) << "\"";
                    break;
            }
            
            if (i < schema_->getNumAttributes() - 1) {
                std::cout << ", ";
            }
        }
        std::cout << "\n";
    }
};

#endif // RECORD_H