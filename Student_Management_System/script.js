const API = "/api/students";
const $ = (id) => document.getElementById(id);
let students = [];

function gradeFor(marks) {
  if (marks >= 90) return "A+";
  if (marks >= 80) return "A";
  if (marks >= 70) return "B";
  if (marks >= 60) return "C";
  if (marks >= 50) return "D";
  return "F";
}

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, ch => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[ch]));
}

function showMessage(message, isError = false) {
  $("message").textContent = message;
  $("message").style.color = isError ? "#ff9aab" : "#91d9b4";
}

async function request(url, options = {}) {
  const response = await fetch(url, {
    ...options,
    headers: { "Content-Type": "application/json", ...(options.headers || {}) }
  });
  const data = response.status === 204 ? {} : await response.json();
  if (!response.ok) throw new Error(data.message || `Request failed (${response.status})`);
  return data;
}

async function loadStudents() {
  try {
    students = await request(API);
    render();
    showMessage("Connected to C++ backend. Student records loaded.");
  } catch (error) {
    showMessage("Cannot connect to C++ backend. Start server.exe and open http://localhost:8080. " + error.message, true);
  }
}

function render() {
  $("studentRows").innerHTML = students.map((s, i) => {
    const grade = gradeFor(Number(s.marks));
    const cls = Number(s.marks) >= 80 ? "good" : (Number(s.marks) < 50 ? "low" : "");
    return `<tr>
      <td>${i + 1}</td><td>${escapeHtml(s.name)}</td><td>${escapeHtml(s.id)}</td>
      <td>${escapeHtml(s.department)}</td><td>${Number(s.marks).toFixed(2)}</td>
      <td><span class="grade ${cls}">${grade}</span></td>
      <td><button class="secondary small-btn" data-edit="${escapeHtml(s.id)}">Edit</button>
      <button class="danger small-btn" data-delete="${escapeHtml(s.id)}">Delete</button></td>
    </tr>`;
  }).join("");

  $("totalCount").textContent = students.length;
  $("passCount").textContent = students.filter(s => Number(s.marks) >= 50).length;
  const best = students.reduce((a, b) => !a || Number(b.marks) > Number(a.marks) ? b : a, null);
  $("topName").textContent = best ? best.name : "—";
  $("highest").textContent = best ? `${Number(best.marks).toFixed(2)}%` : "0%";
  $("bestStudent").textContent = best ? best.name : "—";
  $("bestDetails").textContent = best ? `${best.id} • ${Number(best.marks).toFixed(2)}% • ${gradeFor(Number(best.marks))} Grade` : "No student records yet.";

  const counts = {"A+":0,A:0,B:0,C:0,D:0,F:0};
  students.forEach(s => counts[gradeFor(Number(s.marks))]++);
  $("gradeSummary").textContent = students.length
    ? Object.entries(counts).map(([g,n]) => `${g}: ${n}`).join("   |   ")
    : "No student records yet.";
}

$("studentForm").addEventListener("submit", async (event) => {
  event.preventDefault();
  const record = {
    name: $("name").value.trim(),
    id: $("studentId").value.trim(),
    department: $("department").value.trim(),
    marks: Number($("marks").value)
  };

  if (!record.name || !record.id || !record.department ||
      !Number.isFinite(record.marks) || record.marks < 0 || record.marks > 100) {
    showMessage("Enter all details. Marks must be between 0 and 100.", true);
    return;
  }

  try {
    await request(API, { method: "POST", body: JSON.stringify(record) });
    $("studentForm").reset();
    await loadStudents();
    showMessage("Student added and saved by the C++ backend.");
  } catch (error) {
    showMessage(error.message, true);
  }
});

$("studentRows").addEventListener("click", async (event) => {
  const editId = event.target.dataset.edit;
  const deleteId = event.target.dataset.delete;

  if (editId) {
    const student = students.find(s => s.id === editId);
    if (!student) return;
    const name = prompt("Enter updated student name:", student.name);
    if (name === null) return;
    const department = prompt("Enter updated department:", student.department);
    if (department === null) return;
    const marksText = prompt("Enter updated marks (0-100):", student.marks);
    if (marksText === null) return;
    const marks = Number(marksText);
    if (!name.trim() || !department.trim() || !Number.isFinite(marks) || marks < 0 || marks > 100) {
      showMessage("Invalid update details. Marks must be from 0 to 100.", true);
      return;
    }
    try {
      await request(`${API}/${encodeURIComponent(editId)}`, {
        method: "PUT",
        body: JSON.stringify({ name: name.trim(), department: department.trim(), marks })
      });
      await loadStudents();
      showMessage("Student updated successfully.");
    } catch (error) {
      showMessage(error.message, true);
    }
  }

  if (deleteId) {
    if (!confirm(`Delete student ${deleteId}?`)) return;
    try {
      await request(`${API}/${encodeURIComponent(deleteId)}`, { method: "DELETE" });
      await loadStudents();
      showMessage("Student deleted successfully.");
    } catch (error) {
      showMessage(error.message, true);
    }
  }
});

$("searchBtn").addEventListener("click", () => {
  const id = $("search").value.trim().toLowerCase();
  if (!id) {
    render();
    showMessage("Enter a student ID to search.");
    return;
  }
  const found = students.filter(s => s.id.toLowerCase().includes(id));
  $("studentRows").innerHTML = found.map((s, i) => `<tr>
    <td>${i + 1}</td><td>${escapeHtml(s.name)}</td><td>${escapeHtml(s.id)}</td>
    <td>${escapeHtml(s.department)}</td><td>${Number(s.marks).toFixed(2)}</td>
    <td><span class="grade">${gradeFor(Number(s.marks))}</span></td>
    <td><button class="secondary small-btn" data-edit="${escapeHtml(s.id)}">Edit</button>
    <button class="danger small-btn" data-delete="${escapeHtml(s.id)}">Delete</button></td></tr>`).join("");
  showMessage(found.length ? `${found.length} matching student(s) found.` : "No matching student found.", !found.length);
});

$("refreshBtn").addEventListener("click", loadStudents);
loadStudents();
