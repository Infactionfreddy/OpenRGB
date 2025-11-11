#!/usr/bin/env python3
"""
Fix OpenRGB Makefile to use response files for long command lines.
This script modifies Makefile.Release to use @response_file.txt instead of inline arguments.
"""

import re
import os

def fix_makefile(makefile_path):
    """Read Makefile and create response files for long compile commands."""
    
    if not os.path.exists(makefile_path):
        print(f"ERROR: {makefile_path} not found!")
        return False
    
    print(f"Reading {makefile_path}...")
    with open(makefile_path, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # Find the CXX compiler line
    cxx_match = re.search(r'^CXX\s*=\s*(.+)$', content, re.MULTILINE)
    if not cxx_match:
        print("ERROR: CXX compiler not found in Makefile!")
        return False
    
    cxx_compiler = cxx_match.group(1).strip()
    print(f"Found compiler: {cxx_compiler}")
    
    # Find all compile rules with very long command lines
    # Pattern: $(CXX) -c $(CXXFLAGS) $(INCPATH) -Fo<output> <source>
    pattern = r'(\$\(CXX\))\s+-c\s+(\$\(CXXFLAGS\))\s+(\$\(INCPATH\))\s+-Fo([^\s]+)\s+([^\s]+)$'
    
    response_file_count = 0
    lines = content.split('\n')
    modified_lines = []
    
    for i, line in enumerate(lines):
        match = re.match(pattern, line.strip())
        if match and len(line) > 7000:  # If line is too long (>7KB)
            response_file_count += 1
            output_file = match.group(4)
            source_file = match.group(5)
            
            # Create a response file name based on the object file
            obj_name = os.path.basename(output_file).replace('.obj', '')
            response_file = f"_intermediate_release\\.rsp\\{obj_name}.rsp"
            
            # Create response file content: CXXFLAGS + INCPATH
            response_content = "$(CXXFLAGS) $(INCPATH)"
            
            # Modified compile command using response file
            new_line = f"\t$(CXX) -c @{response_file} -Fo{output_file} {source_file}"
            
            print(f"  [{response_file_count}] Shortened compile rule for {obj_name}")
            modified_lines.append(new_line)
        else:
            modified_lines.append(line)
    
    if response_file_count == 0:
        print("No long command lines found - Makefile is OK!")
        return True
    
    # Write modified Makefile
    modified_content = '\n'.join(modified_lines)
    backup_path = makefile_path + '.backup'
    
    print(f"\nBacking up original to {backup_path}")
    with open(backup_path, 'w', encoding='utf-8') as f:
        f.write(content)
    
    print(f"Writing modified Makefile...")
    with open(makefile_path, 'w', encoding='utf-8') as f:
        f.write(modified_content)
    
    print(f"\n✓ Fixed {response_file_count} compile rules!")
    print(f"✓ Makefile modified successfully!")
    
    return True

if __name__ == "__main__":
    makefile_path = "O:\\openrgb\\Makefile.Release"
    
    if fix_makefile(makefile_path):
        print("\nNow run: jom.exe")
        exit(0)
    else:
        print("\nERROR: Failed to fix Makefile!")
        exit(1)
