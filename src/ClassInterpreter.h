#pragma once

#include <algorithm>
#include <any>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "generated/ClassLangBaseVisitor.h"

class ClassInterpreter : public ClassLangBaseVisitor {
 public:
  struct MemberInfo {
    std::string modifier;
    std::string type;
    std::string name;
  };

  struct ClassInfo {
    std::string name;
    std::vector<MemberInfo> members;
  };

  std::any visitProgram(ClassLangParser::ProgramContext *ctx) override {
    return visit(ctx->classDecl());
  }

  std::any visitClassDecl(ClassLangParser::ClassDeclContext *ctx) override {
    auto members = std::any_cast<std::vector<MemberInfo>>(visit(ctx->members()));
    return ClassInfo{ctx->ID()->getText(), std::move(members)};
  }

  std::any visitMemberList(ClassLangParser::MemberListContext *ctx) override {
    std::vector<MemberInfo> members;
    members.push_back(std::any_cast<MemberInfo>(visit(ctx->member())));

    auto tail = std::any_cast<std::vector<MemberInfo>>(visit(ctx->members()));
    for (auto &member : tail) {
      members.push_back(std::move(member));
    }

    return members;
  }

  std::any visitEmptyMembers(ClassLangParser::EmptyMembersContext *ctx) override {
    (void)ctx;
    return std::vector<MemberInfo>{};
  }

  std::any visitMember(ClassLangParser::MemberContext *ctx) override {
    return MemberInfo{
        std::any_cast<std::string>(visit(ctx->mod())),
        ctx->typeRef()->getText(),
        ctx->ID()->getText(),
    };
  }

  std::any visitPrivateMod(ClassLangParser::PrivateModContext *ctx) override {
    (void)ctx;
    return std::string("private");
  }

  std::any visitPublicMod(ClassLangParser::PublicModContext *ctx) override {
    (void)ctx;
    return std::string("public");
  }

  std::any visitProtectedMod(ClassLangParser::ProtectedModContext *ctx) override {
    (void)ctx;
    return std::string("protected");
  }

  std::any visitDefaultMod(ClassLangParser::DefaultModContext *ctx) override {
    (void)ctx;
    return std::string();
  }

  void validate(const ClassInfo &classInfo) const {
    std::unordered_set<std::string> seen;

    for (const auto &member : classInfo.members) {
      if (seen.find(member.name) != seen.end()) {
        throw std::runtime_error("Semantic error: duplicate field '" + member.name + "'");
      }
      if (member.name == classInfo.name) {
        throw std::runtime_error("Semantic error: field name matches class name");
      }

      seen.insert(member.name);
    }
  }

  void printAst(const ClassInfo &classInfo, std::ostream &out) const {
    out << "Class " << classInfo.name << '\n';
    for (const auto &member : classInfo.members) {
      out << "  Member "
          << (member.modifier.empty() ? "(none)" : member.modifier)
          << " " << member.type << " " << member.name << '\n';
    }
  }

  void printSymbolTable(const ClassInfo &classInfo, std::ostream &out) const {
    out << "Class: " << classInfo.name << '\n';

    if (classInfo.members.empty()) {
      out << "  (no fields)\n";
      return;
    }

    size_t nameWidth = std::string("Field").size();
    size_t typeWidth = std::string("Type").size();
    size_t modWidth = std::string("Modifier").size();

    for (const auto &member : classInfo.members) {
      nameWidth = std::max(nameWidth, member.name.size());
      typeWidth = std::max(typeWidth, member.type.size());
      modWidth = std::max(modWidth, member.modifier.empty() ? std::string("(none)").size()
                                                            : member.modifier.size());
    }

    auto border = [&](char left, char mid, char right) {
      out << left << std::string(nameWidth + 2, '-') << mid << std::string(typeWidth + 2, '-')
          << mid << std::string(modWidth + 2, '-') << right << '\n';
    };

    border('+', '+', '+');
    out << "| " << std::left << std::setw(static_cast<int>(nameWidth)) << "Field"
        << " | " << std::setw(static_cast<int>(typeWidth)) << "Type"
        << " | " << std::setw(static_cast<int>(modWidth)) << "Modifier" << " |\n";
    border('+', '+', '+');

    for (const auto &member : classInfo.members) {
      out << "| " << std::left << std::setw(static_cast<int>(nameWidth)) << member.name
          << " | " << std::setw(static_cast<int>(typeWidth)) << member.type
          << " | " << std::setw(static_cast<int>(modWidth))
          << (member.modifier.empty() ? "(none)" : member.modifier) << " |\n";
    }

    border('+', '+', '+');
  }
};
