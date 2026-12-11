#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <iomanip>
#include <stdexcept>
#include <cctype>
using namespace std;

// Helper function to trim whitespace from both ends of a string
static inline std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";  // all whitespace
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Helper function to split a string by delimiters (space, comma, parentheses)
static vector<string> tokenize(const string &line) {
    vector<string> tokens;
    string token;
    bool inParen = false;
    for (char ch : line) {
        if (isspace(ch) || ch == ',' || ch == '\t') {
            // delimiters (space, comma, tab) separate tokens, if we are not inside parentheses
            if (!inParen) {
                if (!token.empty()) {
                    tokens.push_back(token);
                    token.clear();
                }
                continue;
            }
        }
        if (ch == '(') {
            // treat '(' and ')' as separators but keep them attached to the register inside
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
            inParen = true;
            continue;
        }
        if (ch == ')') {
            inParen = false;
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
            continue;
        }
        token.push_back(ch);
    }
    if (!token.empty()) {
        tokens.push_back(token);
    }
    return tokens;
}

// Maps for register names and opcode/funct values (assuming a MIPS-like ISA)
static unordered_map<string, unsigned int> regCode = {
    // Register name to number mapping
    {"$zero", 0}, {"$0", 0},
    {"$at", 1},
    {"$v0", 2}, {"$v1", 3},
    {"$a0", 4}, {"$a1", 5}, {"$a2", 6}, {"$a3", 7},
    {"$t0", 8}, {"$t1", 9}, {"$t2", 10}, {"$t3", 11}, {"$t4", 12}, {"$t5", 13}, {"$t6", 14}, {"$t7", 15},
    {"$s0", 16}, {"$s1", 17}, {"$s2", 18}, {"$s3", 19}, {"$s4", 20}, {"$s5", 21}, {"$s6", 22}, {"$s7", 23},
    {"$t8", 24}, {"$t9", 25},
    {"$k0", 26}, {"$k1", 27},
    {"$gp", 28}, {"$sp", 29}, {"$fp", 30}, {"$s8", 30},  // $fp and $s8 are the same (frame pointer)
    {"$ra", 31}
};

static unordered_map<string, unsigned int> opcodeMap = {
    // Opcode values for different instructions (opcode for R-type is 0)
    {"add", 0}, {"addu", 0}, {"sub", 0}, {"subu", 0}, {"slt", 0}, {"sltu", 0},
    {"and", 0}, {"or", 0}, {"xor", 0}, {"nor", 0},
    {"sll", 0}, {"srl", 0}, {"sra", 0},
    {"jr", 0}, {"jalr", 0}, {"mfhi", 0}, {"mflo", 0},
    {"mult", 0}, {"multu", 0}, {"div", 0}, {"divu", 0},
    {"addi", 8}, {"addiu", 9}, {"andi", 12}, {"ori", 13}, {"xori", 14}, {"lui", 15}, {"slti", 10}, {"sltiu", 11},
    {"beq", 4}, {"bne", 5}, {"blez", 6}, {"bgtz", 7}, {"bltz", 1}, {"bgez", 1},  // bltz and bgez have same opcode, differ in rt field
    {"j", 2}, {"jal", 3},
    {"lw", 35}, {"lb", 32}, {"sw", 43}, {"sb", 40},
    {"li", 0}, {"la", 0}, {"move", 0}, {"nop", 0}, {"syscall", 0}
    // Note: Pseudo-instructions like li, la, move, nop will be handled separately
};

static unordered_map<string, unsigned int> functMap = {
    // Funct values for R-type instructions
    {"add", 32}, {"addu", 33}, {"sub", 34}, {"subu", 35}, {"slt", 42}, {"sltu", 43},
    {"and", 36}, {"or", 37}, {"xor", 38}, {"nor", 39},
    {"sll", 0}, {"srl", 2}, {"sra", 3},
    {"jr", 8}, {"jalr", 9}, {"mfhi", 16}, {"mflo", 18},
    {"mult", 24}, {"multu", 25}, {"div", 26}, {"divu", 27},
    {"nop", 0}  // NOP is SLL $zero,$zero,0 which has opcode 0 and funct 0
};

// Symbol table for labels (label -> address)
static unordered_map<string, unsigned int> labelMap;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <assembly_file>" << endl;
        return 1;
    }

    string asmFile = argv[1];
    ifstream infile(asmFile);
    if (!infile) {
        cerr << "Error: cannot open assembly file " << asmFile << endl;
        return 1;
    }
    ofstream outBin("no_address.bin");
    ofstream outTxt("output.txt");
    ofstream outHex("program.hex");
    if (!outBin || !outTxt || !outHex) {
        cerr << "Error: cannot open output files for writing." << endl;
        return 1;
    }

    string line;
    unsigned int pc = 0;  // Program counter (instruction address) starting at 0

    /*** First Pass: Gather Labels and their addresses ***/
    while (std::getline(infile, line)) {
        // Remove any comment from the line (anything after '#')
        size_t commentPos = line.find('#');
        if (commentPos != string::npos) {
            line = line.substr(0, commentPos);
        }
        // Trim whitespace
        line = trim(line);
        if (line.empty()) continue;  // skip empty lines

        // If the line is a section directive (.text, .data, etc), skip it for this assembler
        if (!line.empty() && line[0] == '.') {
            // We assume the input is simple and mostly in .text since no data segment is allowed in this project
            continue;
        }

        // Check for label definition (presence of ':')
        size_t colonPos = line.find(':');
        if (colonPos != string::npos) {
            // Extract label name and store its address (PC)
            string label = trim(line.substr(0, colonPos));
            if (!label.empty()) {
                labelMap[label] = pc;
            }
            // Prepare the rest of the line after the label
            line = line.substr(colonPos + 1);
            line = trim(line);
            // **FIX:** If label is alone (no instruction on this line), skip to next line
            if (line.empty()) {
                continue;  // nothing else on this line, move to next line without incrementing PC
            }
            // If there is an instruction after the label on the same line, fall through to handle it
        }

        // If we reach here and line is not empty, it must be an instruction (or data, but data not used here)
        // Each instruction occupies 4 bytes in MIPS
        pc += 4;
    }

    // Reset file stream to beginning for second pass
    infile.clear();
    infile.seekg(0);
    pc = 0;

    // Container to store machine code of each instruction (32-bit values)
    vector<unsigned int> machineCodes;

    /*** Second Pass: Translate Instructions to Machine Code ***/
    while (std::getline(infile, line)) {
        // Remove comments and trim
        size_t commentPos = line.find('#');
        if (commentPos != string::npos) {
            line = line.substr(0, commentPos);
        }
        line = trim(line);
        if (line.empty()) continue;
        if (!line.empty() && line[0] == '.') {
            // Skip assembler directives as before
            continue;
        }
        // Handle label in this line (if any) by removing it
        size_t colonPos = line.find(':');
        if (colonPos != string::npos) {
            // Remove label part including the colon
            line = line.substr(colonPos + 1);
            line = trim(line);
            if (line.empty()) {
                // **FIX:** skip label-only lines in second pass as well
                continue;
            }
        }

        // Now line contains an actual instruction mnemonic and operands
        // Tokenize the instruction line into parts (opcode and operands)
        vector<string> tokens = tokenize(line);
        if (tokens.empty()) {
            continue; // safety check: skip if no tokens (should not happen due to above checks)
        }

        string mnemonic = tokens[0];
        unsigned int machineCode = 0;
        // Determine instruction type by mnemonic and assemble accordingly
        if (mnemonic == "add" || mnemonic == "addu" || mnemonic == "sub" || mnemonic == "subu" ||
            mnemonic == "slt" || mnemonic == "sltu" || mnemonic == "and" || mnemonic == "or" ||
            mnemonic == "xor" || mnemonic == "nor") {
            // R-type format: op rd, rs, rt -> machine code: [opcode(6)=0][rs(5)][rt(5)][rd(5)][shamt(5)=0][funct(6)]
            if (tokens.size() < 4) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rd = tokens[1];
            string rs = tokens[2];
            string rt = tokens[3];
            // Look up register codes (assuming they exist in regCode map)
            if (regCode.find(rs) == regCode.end() || regCode.find(rt) == regCode.end() || regCode.find(rd) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int rsCode = regCode[rs];
            unsigned int rtCode = regCode[rt];
            unsigned int rdCode = regCode[rd];
            unsigned int funct = functMap[mnemonic];
            machineCode = (0 << 26) | (rsCode << 21) | (rtCode << 16) | (rdCode << 11) | (0 << 6) | (funct);
        }
        else if (mnemonic == "mult" || mnemonic == "multu" || mnemonic == "div" || mnemonic == "divu") {
            // R-type (special) format: op rs, rt (these use HI/LO registers, no rd field)
            if (tokens.size() < 3) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rs = tokens[1];
            string rt = tokens[2];
            if (regCode.find(rs) == regCode.end() || regCode.find(rt) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int rsCode = regCode[rs];
            unsigned int rtCode = regCode[rt];
            unsigned int funct = functMap[mnemonic];
            machineCode = (0 << 26) | (rsCode << 21) | (rtCode << 16) | (0 << 11) | (0 << 6) | (funct);
        }
        else if (mnemonic == "jr" || mnemonic == "jalr") {
            // R-type (jump register): jr rs  (jalr rd, rs)
            if (mnemonic == "jr") {
                if (tokens.size() < 2) {
                    cerr << "Error: insufficient operands for jr" << endl;
                    return 1;
                }
                string rs = tokens[1];
                if (regCode.find(rs) == regCode.end()) {
                    cerr << "Error: unknown register in " << line << endl;
                    return 1;
                }
                unsigned int rsCode = regCode[rs];
                unsigned int funct = functMap["jr"];
                machineCode = (0 << 26) | (rsCode << 21) | (0 << 16) | (0 << 11) | (0 << 6) | funct;
            } else { // jalr
                if (tokens.size() < 3) {
                    cerr << "Error: insufficient operands for jalr" << endl;
                    return 1;
                }
                string rd = tokens[1];
                string rs = tokens[2];
                if (regCode.find(rs) == regCode.end() || regCode.find(rd) == regCode.end()) {
                    cerr << "Error: unknown register in " << line << endl;
                    return 1;
                }
                unsigned int rsCode = regCode[rs];
                unsigned int rdCode = regCode[rd];
                unsigned int funct = functMap["jalr"];
                machineCode = (0 << 26) | (rsCode << 21) | (0 << 16) | (rdCode << 11) | (0 << 6) | funct;
            }
        }
        else if (mnemonic == "mfhi" || mnemonic == "mflo") {
            // R-type: mfhi rd  (or mflo rd)
            if (tokens.size() < 2) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rd = tokens[1];
            if (regCode.find(rd) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int rdCode = regCode[rd];
            unsigned int funct = (mnemonic == "mfhi") ? functMap["mfhi"] : functMap["mflo"];
            machineCode = (0 << 26) | (0 << 21) | (0 << 16) | (rdCode << 11) | (0 << 6) | funct;
        }
        else if (mnemonic == "sll" || mnemonic == "srl" || mnemonic == "sra") {
            // R-type (shift): sll rd, rt, shamt
            if (tokens.size() < 4) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rd = tokens[1];
            string rt = tokens[2];
            // shamt might be provided as immediate (string form)
            string shamtStr = tokens[3];
            if (regCode.find(rt) == regCode.end() || regCode.find(rd) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int rtCode = regCode[rt];
            unsigned int rdCode = regCode[rd];
            int shamtVal;
            try {
                shamtVal = stoi(shamtStr, nullptr, 0);
            } catch (std::exception &e) {
                cerr << "Error: invalid shift amount in " << line << endl;
                return 1;
            }
            if (shamtVal < 0 || shamtVal > 31) {
                cerr << "Error: shift amount out of range in " << line << endl;
                return 1;
            }
            unsigned int funct = functMap[mnemonic];
            machineCode = (0 << 26) | (0 << 21) | (rtCode << 16) | (rdCode << 11) | ((shamtVal & 0x1F) << 6) | funct;
        }
        else if (mnemonic == "addi" || mnemonic == "addiu" || mnemonic == "andi" || mnemonic == "ori" ||
                 mnemonic == "xori" || mnemonic == "slti" || mnemonic == "sltiu") {
            // I-type arithmetic immediate: op rt, rs, immediate
            if (tokens.size() < 4) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rt = tokens[1];
            string rs = tokens[2];
            string immStr = tokens[3];
            if (regCode.find(rs) == regCode.end() || regCode.find(rt) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int rsCode = regCode[rs];
            unsigned int rtCode = regCode[rt];
            int immVal;
            try {
                immVal = stoi(immStr, nullptr, 0);  // supports decimal or 0x... hex
            } catch (std::exception &e) {
                cerr << "Error: invalid immediate value in " << line << endl;
                return 1;
            }
            // For simplicity, we won't range-check the immediate here (assume it fits 16 bits signed)
            unsigned int imm = static_cast<unsigned int>(immVal & 0xFFFF);
            unsigned int opcode = opcodeMap[mnemonic];
            machineCode = (opcode << 26) | (rsCode << 21) | (rtCode << 16) | imm;
        }
        else if (mnemonic == "lw" || mnemonic == "lb" || mnemonic == "sw" || mnemonic == "sb") {
            // I-type load/store: op rt, offset(base)
            if (tokens.size() < 3) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            string rt = tokens[1];
            string offsetStr = "0";
            string baseReg = "";
            // The second operand might be in form offset(base) or just (base) if offset is 0
            // Our tokenize function would split "offset($s0)" into ["offset", "$s0"] or just ["$s0"] if no offset given.
            if (tokens[2].find('(') != string::npos) {
                // If parentheses remained (in case tokenize didn’t split), handle here (just in case)
                // (This scenario is unlikely because tokenize logic splits at '(' and ')' as we designed above)
                string op = tokens[2];
                size_t paren = op.find('(');
                offsetStr = (paren == 0 ? "0" : op.substr(0, paren));
                baseReg = op.substr(paren+1);
                if (baseReg.back() == ')') baseReg.pop_back();
            } else {
                // tokens[2] should be the offset or base register depending on how tokenize split
                offsetStr = tokens[2];
                if (tokens.size() >= 4) {
                    baseReg = tokens[3];
                }
            }
            baseReg = trim(baseReg);
            if (baseReg.empty()) {
                // If base register was not provided correctly
                cerr << "Error: malformed memory operand in " << line << endl;
                return 1;
            }
            if (regCode.find(baseReg) == regCode.end() || regCode.find(rt) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            unsigned int baseCode = regCode[baseReg];
            unsigned int rtCode = regCode[rt];
            int offsetVal;
            try {
                offsetVal = stoi(offsetStr, nullptr, 0);
            } catch (std::exception &e) {
                cerr << "Error: invalid offset value in " << line << endl;
                return 1;
            }
            unsigned int offset = static_cast<unsigned int>(offsetVal & 0xFFFF);
            unsigned int opcode = opcodeMap[mnemonic];
            machineCode = (opcode << 26) | (baseCode << 21) | (rtCode << 16) | offset;
        }
        else if (mnemonic == "beq" || mnemonic == "bne" || mnemonic == "blez" || mnemonic == "bgtz" ||
                 mnemonic == "bltz" || mnemonic == "bgez") {
            // I-type branch: op rs, rt, label (for beq, bne) or op rs, label (for blez, bgtz) etc.
            // Note: bltz and bgez use the same opcode with different rt codes (0 and 1 respectively).
            if ((mnemonic == "beq" || mnemonic == "bne") && tokens.size() < 4) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            if ((mnemonic == "blez" || mnemonic == "bgtz") && tokens.size() < 3) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            if ((mnemonic == "bltz" || mnemonic == "bgez") && tokens.size() < 3) {
                cerr << "Error: insufficient operands for " << mnemonic << endl;
                return 1;
            }
            unsigned int opcode = opcodeMap[mnemonic];
            unsigned int rsCode = 0, rtCode = 0;
            string label;
            if (mnemonic == "beq" || mnemonic == "bne") {
                // beq rs, rt, label
                string rs = tokens[1];
                string rt = tokens[2];
                label = tokens[3];
                if (regCode.find(rs) == regCode.end() || regCode.find(rt) == regCode.end()) {
                    cerr << "Error: unknown register in " << line << endl;
                    return 1;
                }
                rsCode = regCode[rs];
                rtCode = regCode[rt];
            } else if (mnemonic == "blez" || mnemonic == "bgtz") {
                // blez rs, label  (rt is 0 for blez, rt is 0 for bgtz as well? Actually, blez uses rt=0, bgtz uses rt=0)
                string rs = tokens[1];
                label = tokens[2];
                if (regCode.find(rs) == regCode.end()) {
                    cerr << "Error: unknown register in " << line << endl;
                    return 1;
                }
                rsCode = regCode[rs];
                rtCode = 0; // as per MIPS encoding for blez/bgtz
            } else if (mnemonic == "bltz" || mnemonic == "bgez") {
                // bltz rs, label (rt = 0), bgez rs, label (rt = 1)
                string rs = tokens[1];
                label = tokens[2];
                if (regCode.find(rs) == regCode.end()) {
                    cerr << "Error: unknown register in " << line << endl;
                    return 1;
                }
                rsCode = regCode[rs];
                rtCode = (mnemonic == "bltz") ? 0 : 1;
            }
            // Calculate branch offset: (targetAddress - (PC+4)) / 4
            if (labelMap.find(label) == labelMap.end()) {
                cerr << "Error: undefined label " << label << " in branch\n";
                return 1;
            }
            unsigned int targetAddr = labelMap[label];
            // Note: PC here is the address of this instruction (since we increment at end of loop or use a separate counter)
            // We can use current pc value which is tracked separately, but for simplicity use machineCodes.size()*4 as current PC.
            unsigned int currentInstrAddr = pc;
            // Branch offset is relative to next instruction, so we add 4 to current address
            int offset = (int)(targetAddr - (currentInstrAddr + 4)) / 4;
            unsigned int imm = static_cast<unsigned int>(offset & 0xFFFF);
            machineCode = (opcode << 26) | (rsCode << 21) | (rtCode << 16) | imm;
        }
        else if (mnemonic == "j" || mnemonic == "jal") {
            // J-type jump: op target
            if (tokens.size() < 2) {
                cerr << "Error: missing target label for " << mnemonic << endl;
                return 1;
            }
            string label = tokens[1];
            if (labelMap.find(label) == labelMap.end()) {
                cerr << "Error: undefined label " << label << " in jump\n";
                return 1;
            }
            unsigned int opcode = opcodeMap[mnemonic];
            // Jump target in machine code is (address >> 2) (lower 28 bits of address, since top 4 bits come from PC)
            unsigned int targetAddr = labelMap[label] >> 2;
            machineCode = (opcode << 26) | (targetAddr & 0x03FFFFFF);
        }
        else if (mnemonic == "li") {
            // Pseudo-instruction: li reg, immediate -> could be implemented as addi reg, $zero, imm (if fits in 16 bits)
            if (tokens.size() < 3) {
                cerr << "Error: insufficient operands for li" << endl;
                return 1;
            }
            string rt = tokens[1];
            string immStr = tokens[2];
            if (regCode.find(rt) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            long immVal;
            try {
                immVal = stol(immStr, nullptr, 0);
            } catch (std::exception &e) {
                cerr << "Error: invalid immediate in li: " << immStr << endl;
                return 1;
            }
            // If the immediate fits in 16 bits, use addi; otherwise, split into lui and ori (assuming simple implementation)
            if (immVal >= -32768 && immVal <= 32767) {
                // Use addi $rt, $zero, imm
                unsigned int rtCode = regCode[rt];
                unsigned int rsCode = 0; // $zero
                unsigned int opcode = opcodeMap["addi"];
                unsigned int imm = static_cast<unsigned int>((int)immVal & 0xFFFF);
                machineCode = (opcode << 26) | (rsCode << 21) | (rtCode << 16) | imm;
            } else {
                // If larger, we will output two instructions: lui and ori (for simplicity within one "li" handling).
                // Compute upper 16 and lower 16 bits
                unsigned long imm = static_cast<unsigned long>(immVal);
                unsigned int upper = (imm >> 16) & 0xFFFF;
                unsigned int lower = imm & 0xFFFF;
                unsigned int rtCode = regCode[rt];
                // lui $rt, upper
                unsigned int machineCode1 = (opcodeMap["lui"] << 26) | (0 << 21) | (rtCode << 16) | upper;
                machineCodes.push_back(machineCode1);
                pc += 4;
                // ori $rt, $rt, lower
                unsigned int machineCode2 = (opcodeMap["ori"] << 26) | (rtCode << 21) | (rtCode << 16) | lower;
                machineCodes.push_back(machineCode2);
                pc += 4;
                // continue to next instruction (we've already added two machine codes for this pseudo)
                continue;
            }
        }
        else if (mnemonic == "la") {
            // Pseudo-instruction: la reg, label (load address of label into reg)
            if (tokens.size() < 3) {
                cerr << "Error: insufficient operands for la" << endl;
                return 1;
            }
            string rt = tokens[1];
            string label = tokens[2];
            if (regCode.find(rt) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            if (labelMap.find(label) == labelMap.end()) {
                cerr << "Error: undefined label " << label << " in la\n";
                return 1;
            }
            unsigned int address = labelMap[label];
            unsigned int rtCode = regCode[rt];
            // la -> lui upper + ori lower
            unsigned int upper = (address >> 16) & 0xFFFF;
            unsigned int lower = address & 0xFFFF;
            unsigned int machineCode1 = (opcodeMap["lui"] << 26) | (0 << 21) | (rtCode << 16) | upper;
            machineCodes.push_back(machineCode1);
            pc += 4;
            unsigned int machineCode2 = (opcodeMap["ori"] << 26) | (rtCode << 21) | (rtCode << 16) | lower;
            machineCodes.push_back(machineCode2);
            pc += 4;
            continue;
        }
        else if (mnemonic == "move") {
            // Pseudo-instruction: move rd, rs (simply an addu or add instruction with $zero)
            if (tokens.size() < 3) {
                cerr << "Error: insufficient operands for move" << endl;
                return 1;
            }
            string rd = tokens[1];
            string rs = tokens[2];
            if (regCode.find(rs) == regCode.end() || regCode.find(rd) == regCode.end()) {
                cerr << "Error: unknown register in " << line << endl;
                return 1;
            }
            // Assemble as: addu rd, rs, $zero
            unsigned int rsCode = regCode[rs];
            unsigned int rtCode = 0; // $zero
            unsigned int rdCode = regCode[rd];
            unsigned int funct = functMap["addu"];
            machineCode = (0 << 26) | (rsCode << 21) | (rtCode << 16) | (rdCode << 11) | (0 << 6) | funct;
        }
        else if (mnemonic == "nop") {
            // NOP (no operation) -> by convention, sll $zero,$zero,0 which is already encoded as opcode 0, funct 0, all regs 0
            machineCode = 0;
        }
        else if (mnemonic == "syscall") {
            // syscall is a special opcode in MIPS (opcode 0, funct 12)
            machineCode = (0 << 26) | 12;
        }
        else {
            cerr << "Error: unrecognized instruction '" << mnemonic << "'" << endl;
            return 1;
        }

        // Add the assembled machine code for this instruction
        machineCodes.push_back(machineCode);
        // Increment the program counter for each normal instruction (4 bytes)
        pc += 4;
    }

    // Write outputs to files:
    // 1. no_address.bin -> binary code for each instruction (32-bit) without addresses
    // 2. output.txt -> (for completeness, we can include addresses here in hex along with binary)
    // 3. program.hex -> machine code in hexadecimal

    pc = 0;
    for (unsigned int code : machineCodes) {
        // Binary string of 32 bits
        std::string binStr = "";
        for (int b = 31; b >= 0; --b) {
            binStr.push_back((code >> b) & 1 ? '1' : '0');
        }
        // Write to no_address.bin (just the 32-bit binary)
        outBin << binStr << "\n";
        // Write to output.txt (address and binary for reference)
        outTxt << std::setw(8) << std::setfill('0') << std::hex << pc 
               << ": " << binStr << std::dec << "\n";
        // Write to program.hex (32-bit value in 8-digit hex)
        outHex << std::setw(8) << std::setfill('0') << std::hex << code << std::endl;
        pc += 4;
    }

    // Close files
    infile.close();
    outBin.close();
    outTxt.close();
    outHex.close();

    cout << "Assembly completed. Output files generated successfully." << endl;
    return 0;
}
