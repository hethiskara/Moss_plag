#!/usr/bin/env python3
"""
Create a student-centric summary report for plagiarism detection
Each student gets ONE row with their plagiarism summary
"""

import re
import os
from collections import defaultdict

def extract_student_name(file_path):
    """Extract the student name from a file path"""
    file_path = file_path.strip()
    parts = re.split(r'[/\\]', file_path)
    if parts:
        return parts[0].replace('_', ' ').strip()
    return file_path

def parse_moss_html(html_content):
    """Parse MOSS HTML and extract comparison rows"""
    pattern = r'<TR><TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD><A HREF="([^"]+)">([^<]+)</A>\s*<TD ALIGN=right>(\d+)'
    matches = re.findall(pattern, html_content)
    
    rows = []
    for match in matches:
        url1, file1, url2, file2, lines = match
        student1 = extract_student_name(file1)
        student2 = extract_student_name(file2)
        
        # Skip same-student comparisons
        if student1.lower() == student2.lower():
            continue
        
        rows.append({
            'url1': url1,
            'file1': file1,
            'url2': url2,
            'file2': file2,
            'lines': int(lines),
            'student1': student1,
            'student2': student2,
        })
    
    return rows

def calculate_similarity_percentage(file_path):
    """Extract similarity percentage from file path"""
    match = re.search(r'\((\d+)%\)', file_path)
    if match:
        return int(match.group(1))
    return 0

def create_student_summary(rows):
    """Create a summary for each student showing their plagiarism cases"""
    student_data = defaultdict(lambda: {
        'cases': [],
        'max_similarity': 0,
        'total_matches': 0,
        'students_matched': set()
    })
    
    for row in rows:
        student1 = row['student1']
        student2 = row['student2']
        
        # Get similarity percentages
        sim1 = calculate_similarity_percentage(row['file1'])
        sim2 = calculate_similarity_percentage(row['file2'])
        
        # Add case for student1
        student_data[student1]['cases'].append({
            'other_student': student2,
            'file1': row['file1'],
            'file2': row['file2'],
            'url': row['url1'],
            'similarity': sim1,
            'lines': row['lines']
        })
        student_data[student1]['max_similarity'] = max(student_data[student1]['max_similarity'], sim1)
        student_data[student1]['total_matches'] += 1
        student_data[student1]['students_matched'].add(student2)
        
        # Add case for student2
        student_data[student2]['cases'].append({
            'other_student': student1,
            'file1': row['file2'],
            'file2': row['file1'],
            'url': row['url2'],
            'similarity': sim2,
            'lines': row['lines']
        })
        student_data[student2]['max_similarity'] = max(student_data[student2]['max_similarity'], sim2)
        student_data[student2]['total_matches'] += 1
        student_data[student2]['students_matched'].add(student1)
    
    # Sort cases by similarity (highest first) for each student
    for student in student_data:
        student_data[student]['cases'].sort(key=lambda x: x['similarity'], reverse=True)
    
    return student_data

def create_summary_html(student_data, original_html):
    """Create a beautiful student-centric summary HTML report"""
    
    # Sort students alphabetically
    sorted_students = sorted(student_data.keys())
    
    # Create rows with expandable details
    table_rows = []
    for i, student in enumerate(sorted_students, 1):
        data = student_data[student]
        max_sim = data['max_similarity']
        num_students = len(data['students_matched'])
        num_cases = data['total_matches']
        
        # Determine risk level and color
        if max_sim >= 70:
            risk_level = "🔴 High Risk"
            risk_class = "high-risk"
        elif max_sim >= 40:
            risk_level = "🟡 Medium Risk"
            risk_class = "medium-risk"
        else:
            risk_level = "🟢 Low Risk"
            risk_class = "low-risk"
        
        # Create detail rows (initially hidden)
        detail_rows = []
        for j, case in enumerate(data['cases'], 1):
            detail_rows.append(f'''
            <tr class="detail-row detail-{i}" style="display:none;">
                <td style="padding-left: 40px;">└─ {j}</td>
                <td><a href="{case['url']}" target="_blank">{case['file1']}</a></td>
                <td>{case['other_student']}</td>
                <td style="text-align:center; font-weight:bold; color: {"#e74c3c" if case["similarity"] >= 70 else "#f39c12" if case["similarity"] >= 40 else "#27ae60"};">{case['similarity']}%</td>
                <td style="text-align:right;">{case['lines']}</td>
            </tr>''')
        
        # Create main student row
        row_class = 'even' if i % 2 == 0 else 'odd'
        table_rows.append(f'''
        <tr class="student-row {row_class} {risk_class}" onclick="toggleDetails({i})" style="cursor:pointer;">
            <td><span class="toggle-icon" id="icon-{i}">▶</span> {i}</td>
            <td><strong>{student}</strong></td>
            <td style="text-align:center;">{num_students}</td>
            <td style="text-align:center;">{num_cases}</td>
            <td style="text-align:center; font-weight:bold; font-size:18px;">{max_sim}%</td>
            <td style="text-align:center;">{risk_level}</td>
        </tr>
        {''.join(detail_rows)}''')
    
    table_html = '\n'.join(table_rows)
    
    # Extract header information
    header_match = re.search(r'<H1>.*?</H1>.*?<PRE>.*?</PRE>', original_html, re.DOTALL)
    header = header_match.group(0) if header_match else '<H1>Moss Results</H1>'
    
    html = f'''<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<title>MOSS Plagiarism Report - Student Summary</title>
<style>
body {{
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
    margin: 40px;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    line-height: 1.6;
    min-height: 100vh;
}}
.container {{
    max-width: 1600px;
    margin: 0 auto;
    background: white;
    padding: 40px;
    border-radius: 12px;
    box-shadow: 0 10px 40px rgba(0,0,0,0.3);
}}
h1 {{
    color: #2c3e50;
    border-bottom: 4px solid #667eea;
    padding-bottom: 15px;
    margin-bottom: 30px;
}}
pre {{
    background: #f8f9fa;
    padding: 15px;
    border-radius: 6px;
    border-left: 4px solid #667eea;
}}
.info {{
    background: linear-gradient(135deg, #e3f2fd 0%, #f3e5f5 100%);
    padding: 20px;
    border-radius: 8px;
    margin: 20px 0;
    border-left: 5px solid #667eea;
}}
.info strong {{
    color: #667eea;
    font-size: 18px;
}}
.stats {{
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
    gap: 20px;
    margin: 30px 0;
}}
.stat-box {{
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 25px;
    border-radius: 10px;
    text-align: center;
    box-shadow: 0 4px 15px rgba(102,126,234,0.3);
    transition: transform 0.3s;
}}
.stat-box:hover {{
    transform: translateY(-5px);
}}
.stat-number {{
    font-size: 36px;
    font-weight: bold;
    margin-bottom: 8px;
}}
.stat-label {{
    font-size: 14px;
    opacity: 0.95;
    text-transform: uppercase;
    letter-spacing: 1px;
}}
table {{
    width: 100%;
    border-collapse: collapse;
    margin-top: 30px;
    box-shadow: 0 2px 8px rgba(0,0,0,0.1);
}}
th {{
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 18px 15px;
    text-align: left;
    font-weight: 600;
    text-transform: uppercase;
    font-size: 13px;
    letter-spacing: 0.5px;
    position: sticky;
    top: 0;
    z-index: 10;
}}
td {{
    padding: 15px;
    border-bottom: 1px solid #e0e0e0;
}}
.student-row {{
    font-weight: 500;
    transition: all 0.2s;
}}
.student-row:hover {{
    background-color: #e8eaf6 !important;
    box-shadow: 0 2px 8px rgba(0,0,0,0.1);
}}
.student-row.odd {{
    background-color: #ffffff;
}}
.student-row.even {{
    background-color: #f8f9fa;
}}
.detail-row {{
    background-color: #f0f4f8 !important;
    font-size: 14px;
    border-left: 4px solid #667eea;
}}
.detail-row:hover {{
    background-color: #e3f2fd !important;
}}
.high-risk {{
    border-left: 5px solid #e74c3c;
}}
.medium-risk {{
    border-left: 5px solid #f39c12;
}}
.low-risk {{
    border-left: 5px solid #27ae60;
}}
a {{
    color: #667eea;
    text-decoration: none;
    font-weight: 500;
}}
a:hover {{
    color: #764ba2;
    text-decoration: underline;
}}
.toggle-icon {{
    display: inline-block;
    width: 20px;
    transition: transform 0.3s;
    font-size: 12px;
}}
.toggle-icon.open {{
    transform: rotate(90deg);
}}
.footer {{
    margin-top: 40px;
    padding-top: 30px;
    border-top: 2px solid #e0e0e0;
    color: #7f8c8d;
    font-size: 14px;
    text-align: center;
}}
.legend {{
    display: flex;
    gap: 30px;
    justify-content: center;
    margin: 20px 0;
    padding: 15px;
    background: #f8f9fa;
    border-radius: 8px;
}}
.legend-item {{
    display: flex;
    align-items: center;
    gap: 8px;
}}
.legend-color {{
    width: 30px;
    height: 20px;
    border-radius: 4px;
}}
</style>
</head>
<body>
<div class="container">
{header}

<div class="info">
<strong>📊 Student-Centric Plagiarism Summary</strong><br>
• Click on any student row to expand and see detailed plagiarism cases<br>
• Same-student comparisons (e.g., Assignment 1 vs Assignment 2) are excluded<br>
• Shows only matches between different students<br>
• Results sorted alphabetically by student name
</div>

<div class="stats">
<div class="stat-box">
<div class="stat-number">{len(student_data)}</div>
<div class="stat-label">Students Analyzed</div>
</div>
<div class="stat-box">
<div class="stat-number">{sum(len(d['students_matched']) for d in student_data.values()) // 2}</div>
<div class="stat-label">Unique Pairs</div>
</div>
<div class="stat-box">
<div class="stat-number">{len([s for s, d in student_data.items() if d['max_similarity'] >= 70])}</div>
<div class="stat-label">High Risk Cases</div>
</div>
</div>

<div class="legend">
<div class="legend-item">
<div class="legend-color" style="background:#e74c3c;"></div>
<span>🔴 High Risk (≥70%)</span>
</div>
<div class="legend-item">
<div class="legend-color" style="background:#f39c12;"></div>
<span>🟡 Medium Risk (40-69%)</span>
</div>
<div class="legend-item">
<div class="legend-color" style="background:#27ae60;"></div>
<span>🟢 Low Risk (<40%)</span>
</div>
</div>

<table>
<thead>
<tr>
<th style="width: 60px;">▶</th>
<th style="width: 25%;">Student Name</th>
<th style="width: 12%; text-align:center;">Students Matched</th>
<th style="width: 12%; text-align:center;">Total Cases</th>
<th style="width: 15%; text-align:center;">Max Similarity</th>
<th style="width: 15%; text-align:center;">Risk Level</th>
</tr>
</thead>
<tbody>
{table_html}
</tbody>
</table>

<div class="footer">
<p><strong>How to use this report:</strong></p>
<p>1. Review students with High Risk (red) or Medium Risk (yellow) flags</p>
<p>2. Click on a student row to see all their plagiarism cases</p>
<p>3. Click the blue file links to see detailed side-by-side code comparison</p>
<p>4. Use this to quickly identify and discuss cases with individual students</p>
<br>
<p>Generated by MOSS (Measure of Software Similarity) - Stanford University</p>
</div>
</div>

<script>
function toggleDetails(studentId) {{
    const details = document.querySelectorAll('.detail-' + studentId);
    const icon = document.getElementById('icon-' + studentId);
    const isHidden = details[0].style.display === 'none';
    
    details.forEach(row => {{
        row.style.display = isHidden ? 'table-row' : 'none';
    }});
    
    if (isHidden) {{
        icon.classList.add('open');
        icon.textContent = '▼';
    }} else {{
        icon.classList.remove('open');
        icon.textContent = '▶';
    }}
}}

// Optional: Add keyboard shortcut to expand/collapse all
document.addEventListener('keydown', function(e) {{
    if (e.key === 'e' || e.key === 'E') {{
        // Toggle all
        const firstDetail = document.querySelector('.detail-row');
        const shouldShow = firstDetail.style.display === 'none';
        
        document.querySelectorAll('.detail-row').forEach(row => {{
            row.style.display = shouldShow ? 'table-row' : 'none';
        }});
        
        document.querySelectorAll('.toggle-icon').forEach(icon => {{
            if (shouldShow) {{
                icon.classList.add('open');
                icon.textContent = '▼';
            }} else {{
                icon.classList.remove('open');
                icon.textContent = '▶';
            }}
        }});
    }}
}});
</script>
</body>
</html>'''
    
    return html

def process_report(input_file, output_file=None):
    """Process MOSS report and create student summary"""
    if not os.path.exists(input_file):
        print(f"❌ Error: File not found: {input_file}")
        return False
    
    print(f"📖 Reading {input_file}...")
    with open(input_file, 'r', encoding='utf-8', errors='ignore') as f:
        html_content = f.read()
    
    print("🔍 Parsing comparisons...")
    rows = parse_moss_html(html_content)
    print(f"   Found {len(rows)} inter-student comparisons (same-student cases excluded)")
    
    if not rows:
        print("⚠️  No inter-student comparisons found")
        return False
    
    print("👥 Creating student summary...")
    student_data = create_student_summary(rows)
    print(f"   Analyzed {len(student_data)} students")
    
    print("✨ Generating HTML report...")
    summary_html = create_summary_html(student_data, html_content)
    
    if output_file is None:
        base_name = os.path.splitext(input_file)[0]
        output_file = f"{base_name}_STUDENT_SUMMARY.html"
    
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(summary_html)
    
    print(f"✅ Summary report saved: {output_file}")
    print(f"📁 Full path: {os.path.abspath(output_file)}")
    
    # Print some stats
    high_risk = [s for s, d in student_data.items() if d['max_similarity'] >= 70]
    if high_risk:
        print(f"\n⚠️  High risk students ({len(high_risk)}):")
        for student in sorted(high_risk):
            print(f"   • {student} - Max similarity: {student_data[student]['max_similarity']}%")
    
    return True

def main():
    print("=" * 60)
    print("👥 MOSS Student Summary Report Generator")
    print("=" * 60)
    print()
    
    report_dir = "plagiarism_reports"
    
    if not os.path.exists(report_dir):
        print(f"❌ Error: {report_dir} directory not found!")
        return
    
    # Find all MOSS report HTML files
    html_files = []
    for root, dirs, files in os.walk(report_dir):
        for file in files:
            if file.startswith('moss_report_') and file.endswith('.html') and 'STUDENT_SUMMARY' not in file and 'formatted' not in file:
                html_files.append(os.path.join(root, file))
    
    if not html_files:
        print(f"⚠️  No MOSS report files found in {report_dir}")
        return
    
    print(f"Found {len(html_files)} report(s)\n")
    
    for html_file in html_files:
        process_report(html_file)
        print()
    
    print("=" * 60)
    print("✅ Student summary reports generated!")
    print("=" * 60)
    print("\n💡 Tip: Press 'E' key to expand/collapse all students")

if __name__ == "__main__":
    main()


