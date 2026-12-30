#!/usr/bin/env python3
"""
Type Registry Scanner for Rhea Engine
Scans C++ headers and resource property registrations to generate the type registry cache.

Usage:
    python scan_types.py <project_root> [output_json]

Example:
    python scan_types.py Rhea .rhea/type_registry.json
"""

import re
import json
import os
import sys
from pathlib import Path
from typing import List, Dict, Optional
from dataclasses import dataclass, asdict, field

@dataclass
class PropertyInfo:
    name: str
    propertyType: str
    baseType: str
    label: str = ""
    flags: List[str] = field(default_factory=list)
    isReference: bool = False

@dataclass
class TypeInfo:
    typeId: str
    cppClass: str
    baseClass: str
    headerPath: str
    isVirtual: bool = False
    kind: str = "Runtime"
    enumValues: List[str] = field(default_factory=list)
    properties: List[PropertyInfo] = field(default_factory=list)

class TypeScanner:
    """Scans reflected types and registered resource properties."""

    # RECLASS with explicit URI: RECLASS(ClassName, BaseClass, "//uri")
    RECLASS_PATTERN = re.compile(
        r'RECLASS\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*,\s*"([^"]+)"\s*\)'
    )
    RECLASS_VIRTUAL_PATTERN = re.compile(
        r'RECLASS_VIRTUAL\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*,\s*"([^"]+)"\s*\)'
    )
    RECLASS_ROOT_PATTERN = re.compile(
        r'RECLASS_ROOT\s*\(\s*(\w+)\s*,\s*"([^"]+)"\s*\)'
    )

    # MECLASS without URI: MECLASS(ClassName, BaseClass)
    # Uses stringified class name as type ID: #_MeClass → "ClassName"
    MECLASS_PATTERN = re.compile(
        r'MECLASS\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*\)'
    )
    MECLASS_VIRTUAL_PATTERN = re.compile(
        r'MECLASS_VIRTUAL\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*\)'
    )

    RESTRUCT_PATTERN = re.compile(
        r'RESTRUCT\s*\(\s*([\w:]+)\s*,\s*"([^"]+)"\s*\)'
    )
    REENUM_PATTERN = re.compile(
        r'REENUM\s*\(\s*([\w:]+)\s*,\s*"([^"]+)"\s*(?:,\s*(.*?))?\s*\)'
    )

    # REPROPERTY: REPROPERTY(Type, "name", Label("UI Label"), Edit, Read);
    REPROPERTY_PATTERN = re.compile(
        r'REPROPERTY\s*\(\s*'
        r'([\w:<>]+)\s*,\s*'           # Type (z.B. rhea::Position, Ref<rhea::Mesh>)
        r'"([^"]+)"\s*'                # Property Name
        r'(?:,\s*(.+?))?\s*'           # Optional: Attributes (Label, Edit, Read, etc.)
        r'\);'
    )

    REF_MEMBER_PATTERN = re.compile(
        r'\b(?:rhea::)?Ref\s*<\s*([\w:]+)\s*>\s+(\w+)\s*(?:;|=|\{)'
    )
    RESOURCE_PROPERTY_PATTERN = re.compile(
        r'\bregisterResourceProperty\s*\(\s*\w+\s*,\s*"([^"\n]+)"\s*,\s*'
        r'&\s*([\w:]+)::(\w+)\s*,\s*(?:rhea::)?ResourceUsage::\w+\s*\)\s*;'
    )
    # Keep string literals (including // type URIs) intact while masking comments.
    COMMENT_PATTERN = re.compile(r"\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'|//[^\n]*|/\*[\s\S]*?\*/")

    @classmethod
    def _without_comments(cls, content):
        return cls.COMMENT_PATTERN.sub(
            lambda m: ''.join('\n' if c == '\n' else ' ' for c in m[0])
            if m[0].startswith('/') else m[0], content)

    def __init__(self):
        self.types: List[TypeInfo] = []
        self.current_type: Optional[TypeInfo] = None
        self._ref_members: Dict[str, Dict[str, str]] = {}
        self._registrations = []

    def scan_file(self, file_path: Path, resolve=True) -> None:
        """Scan a header or implementation file."""
        file_path = Path(file_path)
        try:
            with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
                content = self._without_comments(f.read())

            if file_path.suffix in ('.h', '.hpp'):
                self._scan_reclass(content, file_path)
                self._scan_meclass(content, file_path)
                self._scan_restruct(content, file_path)
                self._scan_reenum(content, file_path)

            self._registrations.extend(self.RESOURCE_PROPERTY_PATTERN.findall(content))
            if resolve:
                self._resolve_resource_properties()

        except Exception as e:
            print(f"Error scanning {file_path}: {e}", file=sys.stderr)

    def _scan_reclass(self, content: str, file_path: Path):
        """Scan for RECLASS macros"""
        for match in self.RECLASS_ROOT_PATTERN.finditer(content):
            class_name, resource_id = match.groups()
            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=class_name,
                baseClass="",
                headerPath=str(file_path)
            )

            self._scan_properties_for_type(content, match.end(), type_info)
            self.types.append(type_info)
            print(f"  Found (root): {class_name} -> {resource_id} ({len(type_info.properties)} properties)")

        for match in self.RECLASS_PATTERN.finditer(content):
            class_name = match.group(1)
            base_class = match.group(2)
            resource_id = match.group(3)

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=class_name,
                baseClass=base_class,
                headerPath=str(file_path)
            )

            # Search properties for this type after the RECLASS macro
            self._scan_properties_for_type(content, match.end(), type_info)

            self.types.append(type_info)
            print(f"  Found: {class_name} -> {resource_id} ({len(type_info.properties)} properties)")

        for match in self.RECLASS_VIRTUAL_PATTERN.finditer(content):
            class_name = match.group(1)
            base_class = match.group(2)
            resource_id = match.group(3)

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=class_name,
                baseClass=base_class,
                headerPath=str(file_path),
                isVirtual=True
            )

            self._scan_properties_for_type(content, match.end(), type_info)

            self.types.append(type_info)
            print(f"  Found (virtual): {class_name} -> {resource_id} ({len(type_info.properties)} properties)")

    def _scan_meclass(self, content: str, file_path: Path):
        """Scan for MECLASS macros"""
        for match in self.MECLASS_PATTERN.finditer(content):
            class_name = match.group(1)
            base_class = match.group(2)
            resource_id = class_name

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=class_name,
                baseClass=base_class,
                headerPath=str(file_path)
            )

            self._scan_properties_for_type(content, match.end(), type_info)

            self.types.append(type_info)
            print(f"  Found (MECLASS): {class_name} -> {resource_id} ({len(type_info.properties)} properties)")

        for match in self.MECLASS_VIRTUAL_PATTERN.finditer(content):
            class_name = match.group(1)
            base_class = match.group(2)
            resource_id = class_name

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=class_name,
                baseClass=base_class,
                headerPath=str(file_path),
                isVirtual=True
            )

            self._scan_properties_for_type(content, match.end(), type_info)

            self.types.append(type_info)
            print(f"  Found (MECLASS_VIRTUAL): {class_name} -> {resource_id} ({len(type_info.properties)} properties)")

    def _scan_restruct(self, content: str, file_path: Path):
        """Scan for RESTRUCT macros"""
        for match in self.RESTRUCT_PATTERN.finditer(content):
            struct_name = match.group(1)
            resource_id = match.group(2)

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=struct_name,
                baseClass="",
                headerPath=str(file_path),
                kind="Struct"
            )

            self._scan_properties_for_type(content, match.start(), type_info)

            self.types.append(type_info)
            print(f"  Found (RESTRUCT): {struct_name} -> {resource_id} ({len(type_info.properties)} properties)")

    def _scan_reenum(self, content: str, file_path: Path):
        """Scan for REENUM macros"""
        for match in self.REENUM_PATTERN.finditer(content):
            enum_name = match.group(1)
            resource_id = match.group(2)
            enum_values = []

            if match.group(3):
                enum_values = [value.strip() for value in match.group(3).split(',') if value.strip()]

            type_info = TypeInfo(
                typeId=resource_id,
                cppClass=enum_name,
                baseClass="",
                headerPath=str(file_path),
                kind="Enum",
                enumValues=enum_values
            )

            self.types.append(type_info)
            print(f"  Found (REENUM): {enum_name} -> {resource_id} ({len(type_info.enumValues)} values)")

    def _find_containing_scope_start(self, content: str, macro_pos: int) -> int:
        return content.rfind('{', 0, macro_pos)

    def _find_matching_scope_end(self, content: str, open_pos: int) -> int:
        depth = 0
        for i in range(open_pos, len(content)):
            if content[i] == '{':
                depth += 1
            elif content[i] == '}':
                depth -= 1
            if depth == 0:
                return i
        return -1

    def _scan_properties_for_type(self, content: str, macro_pos: int, type_info: TypeInfo):
        """Scan REPROPERTY macros after the type definition"""
        # Find the opening '{' of the class/struct definition
        open_pos = self._find_containing_scope_start(content, macro_pos)
        if open_pos == -1:
            return
        # Find the matching closing '}' of the class/struct definition
        close_pos = self._find_matching_scope_end(content, open_pos)
        if close_pos == -1:
            return

        property_section = content[open_pos:close_pos]
        self._ref_members[type_info.typeId] = {
            member: target for target, member in self.REF_MEMBER_PATTERN.findall(property_section)
        }

        for match in self.REPROPERTY_PATTERN.finditer(property_section):
            prop_type = match.group(1).strip()
            prop_name = match.group(2).strip()
            attributes = match.group(3).strip() if match.group(3) else ""

            prop_info = self._parse_property(prop_type, prop_name, attributes)
            type_info.properties.append(prop_info)

    def _parse_property(self, prop_type: str, prop_name: str, attributes: str) -> PropertyInfo:
        """Parse REPROPERTY attributes"""
        label = prop_name  # Default label
        flags = []
        is_reference = False
        base_type = prop_type

        # Parse Ref<T>
        if prop_type.startswith('Ref<'):
            is_reference = True
            flags.append('Reference')
            # Extract T from Ref<T>
            start = 4
            end = prop_type.rfind('>')
            if end != -1:
                base_type = prop_type[start:end].strip()

        # Parse attributes: Label("..."), Edit, Read, etc.
        if attributes:
            # Label("...")
            label_match = re.search(r'Label\s*\(\s*"([^"]+)"\s*\)', attributes)
            if label_match:
                label = label_match.group(1)

            # Flags
            if 'Edit' in attributes:
                flags.append('Edit')
            if 'Read' in attributes:
                flags.append('Read')
            if 'Write' in attributes:
                flags.append('Write')
            if 'Serialize' in attributes:
                flags.append('Serialize')

        return PropertyInfo(
            name=prop_name,
            propertyType=prop_type,
            baseType=base_type,
            label=label,
            flags=flags,
            isReference=is_reference
        )

    def _resolve_resource_properties(self):
        for name, owner, member in self._registrations:
            # Class names in RECLASS are commonly unqualified. Do not guess if
            # two reflected classes have the same name and member.
            candidates = [t for t in self.types
                          if t.cppClass.split('::')[-1] == owner.split('::')[-1]
                          and member in self._ref_members.get(t.typeId, {})]
            exact = [t for t in candidates if t.cppClass == owner]
            if '::' in owner and exact:
                candidates = exact
            if len(candidates) != 1:
                continue
            info = candidates[0]
            target = self._ref_members[info.typeId][member]
            prop = next((p for p in info.properties if p.name == name), None)
            if prop is None:
                prop = PropertyInfo(name, f'Ref<{target}>', target, name,
                                    ['Read', 'Write', 'Edit', 'Serialize', 'Reference'], True)
                info.properties.append(prop)
            else:
                # The registered member determines the type. Retain explicit UI metadata.
                prop.propertyType = f'Ref<{target}>'
                prop.baseType = target
                prop.isReference = True
                if 'Reference' not in prop.flags:
                    prop.flags.append('Reference')

    def scan_directory(self, directory: Path) -> None:
        """Scan all headers first, then implementations, independent of directory order."""
        for extension in ('*.h', '*.hpp', '*.cpp', '*.cc', '*.cxx'):
            for file_path in sorted(directory.rglob(extension)):
                self.scan_file(file_path, resolve=False)
        self._resolve_resource_properties()

    def scan_project(self, project_root: str) -> None:
        """Scan entire project"""
        self.types.clear()
        self._ref_members.clear()
        self._registrations.clear()
        root = Path(project_root)
        if not root.exists():
            print(f"Error: Project root {project_root} does not exist", file=sys.stderr)
            return

        print(f"Scanning {project_root} for RECLASS/MECLASS/REPROPERTY macros...")
        self.scan_directory(root)
        print(f"Scanned {len(self.types)} types")

    def save_registry(self, output_path: str) -> None:
        """Save type registry to JSON"""
        output = Path(output_path)
        output.parent.mkdir(parents=True, exist_ok=True)

        registry = {
            "version": "1.0",
            "types": [asdict(t) for t in self.types]
        }

        with open(output, 'w', encoding='utf-8') as f:
            json.dump(registry, f, indent=2)

        print(f"Registry saved to {output_path}")


def main():
    if len(sys.argv) < 2:
        print("Usage: python scan_types.py <project_root> [output_json]")
        print("Example: python scan_types.py Rhea .rhea/type_registry.json")
        sys.exit(1)

    project_root = sys.argv[1]
    output_json = sys.argv[2] if len(sys.argv) > 2 else ".rhea/type_registry.json"

    scanner = TypeScanner()
    scanner.scan_project(project_root)
    scanner.save_registry(output_json)


if __name__ == "__main__":
    main()
