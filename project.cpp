#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <limits>
using namespace std;

struct Patient { int id, age; string name, contact, address; };
struct Test { int id, dept, hours; string name, sample; double price; };
struct Request { int id, patient; vector<int> tests; string date, provider, status; };
struct Sample { int id, request, test; string date, time, condition, section, status; };
struct Result { int sample; string value, unit, reference; vector<string> history; };
struct Report { int request; string date, status; };
struct Payment { int request; double total, paid; };

string ask(string prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    if (value.empty()) throw runtime_error("This field cannot be empty.");
    return value;
}

int number(string text, int minimum = 0) {
    try {
        int value = stoi(text);
        if (value < minimum) throw runtime_error("Number is outside the allowed range.");
        return value;
    } catch (...) {
        throw runtime_error("Enter a valid whole number.");
    }
}

double money(string text) {
    try {
        double value = stod(text);
        if (value < 0) throw runtime_error("Amount cannot be negative.");
        return value;
    } catch (...) {
        throw runtime_error("Enter a valid amount.");
    }
}

template<class T>
T* findId(vector<T>& items, int id) {
    for (auto& item : items)
        if (item.id == id) return &item;
    return nullptr;
}

class LabSystem {
    vector<Patient> patients;
    vector<Test> tests;
    vector<Request> requests;
    vector<Sample> samples;
    vector<Result> results;
    vector<Report> reports;
    vector<Payment> payments;

    int nextPatient = 1, nextTest = 1, nextRequest = 1, nextSample = 1;

    template<class T>
    static void put(ofstream& file, const T& value) {
        file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }

    static void putString(ofstream& file, const string& value) {
        size_t length = value.size();
        put(file, length);
        file.write(value.data(), length);
    }

    template<class T>
    static void get(ifstream& file, T& value) {
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
    }

    static void getString(ifstream& file, string& value) {
        size_t length;
        get(file, length);
        value.resize(length);
        file.read(&value[0], length);
    }

    Request* findRequest(int id) {
        for (auto& request : requests)
            if (request.id == id) return &request;
        return nullptr;
    }

    Sample* findSample(int id) {
        for (auto& sample : samples)
            if (sample.id == id) return &sample;
        return nullptr;
    }

    void save() {
        ofstream file("lab_data.txt");
        if (!file) throw runtime_error("Cannot write lab_data.txt");

        file << nextPatient << ' ' << nextTest << ' '
             << nextRequest << ' ' << nextSample << '\n';

        file << patients.size() << '\n';
        for (auto& p : patients)
            file << p.id << ' ' << p.age << ' ' << quoted(p.name) << ' '
                 << quoted(p.contact) << ' ' << quoted(p.address) << '\n';

        file << tests.size() << '\n';
        for (auto& t : tests)
            file << t.id << ' ' << t.dept << ' ' << t.hours << ' '
                 << setprecision(17) << t.price << ' '
                 << quoted(t.name) << ' ' << quoted(t.sample) << '\n';

        file << requests.size() << '\n';
        for (auto& r : requests) {
            file << r.id << ' ' << r.patient << ' ' << quoted(r.date) << ' '
                 << quoted(r.provider) << ' ' << quoted(r.status) << ' '
                 << r.tests.size();
            for (int id : r.tests) file << ' ' << id;
            file << '\n';
        }

        file << samples.size() << '\n';
        for (auto& s : samples)
            file << s.id << ' ' << s.request << ' ' << s.test << ' '
                 << quoted(s.date) << ' ' << quoted(s.time) << ' '
                 << quoted(s.condition) << ' ' << quoted(s.section) << ' '
                 << quoted(s.status) << '\n';

        file << results.size() << '\n';
        for (auto& r : results) {
            file << r.sample << ' ' << quoted(r.value) << ' '
                 << quoted(r.unit) << ' ' << quoted(r.reference) << ' '
                 << r.history.size();
            for (auto& item : r.history) file << ' ' << quoted(item);
            file << '\n';
        }

        file << reports.size() << '\n';
        for (auto& r : reports)
            file << r.request << ' ' << quoted(r.date) << ' '
                 << quoted(r.status) << '\n';

        file << payments.size() << '\n';
        for (auto& p : payments)
            file << p.request << ' ' << setprecision(17)
                 << p.total << ' ' << p.paid << '\n';

        ofstream binary("lab_data.bin", ios::binary);
        if (!binary) throw runtime_error("Cannot write lab_data.bin");

        put(binary, nextPatient);
        put(binary, nextTest);
        put(binary, nextRequest);
        put(binary, nextSample);

        auto writeCount = [&](auto& items) {
            size_t count = items.size();
            put(binary, count);
        };

        writeCount(patients);
        for (auto& p : patients) {
            put(binary, p.id);
            put(binary, p.age);
            putString(binary, p.name);
            putString(binary, p.contact);
            putString(binary, p.address);
        }

        writeCount(tests);
        for (auto& t : tests) {
            put(binary, t.id);
            put(binary, t.dept);
            put(binary, t.hours);
            put(binary, t.price);
            putString(binary, t.name);
            putString(binary, t.sample);
        }

        writeCount(requests);
        for (auto& r : requests) {
            put(binary, r.id);
            put(binary, r.patient);
            putString(binary, r.date);
            putString(binary, r.provider);
            putString(binary, r.status);
            size_t count = r.tests.size();
            put(binary, count);
            for (int id : r.tests) put(binary, id);
        }

        writeCount(samples);
        for (auto& s : samples) {
            put(binary, s.id);
            put(binary, s.request);
            put(binary, s.test);
            putString(binary, s.date);
            putString(binary, s.time);
            putString(binary, s.condition);
            putString(binary, s.section);
            putString(binary, s.status);
        }

        writeCount(results);
        for (auto& r : results) {
            put(binary, r.sample);
            putString(binary, r.value);
            putString(binary, r.unit);
            putString(binary, r.reference);
            size_t count = r.history.size();
            put(binary, count);
            for (auto& item : r.history) putString(binary, item);
        }

        writeCount(reports);
        for (auto& r : reports) {
            put(binary, r.request);
            putString(binary, r.date);
            putString(binary, r.status);
        }

        writeCount(payments);
        for (auto& p : payments) {
            put(binary, p.request);
            put(binary, p.total);
            put(binary, p.paid);
        }

        cout << "Saved to lab_data.txt and lab_data.bin.\n";
    }

    void load() {
        ifstream file("lab_data.txt");
        if (!file) {
            cout << "No saved records found yet.\n";
            return;
        }

        size_t count;
        file >> nextPatient >> nextTest >> nextRequest >> nextSample;

        file >> count;
        patients.resize(count);
        for (auto& p : patients)
            file >> p.id >> p.age >> quoted(p.name)
                 >> quoted(p.contact) >> quoted(p.address);

        file >> count;
        tests.resize(count);
        for (auto& t : tests)
            file >> t.id >> t.dept >> t.hours >> t.price
                 >> quoted(t.name) >> quoted(t.sample);

        file >> count;
        requests.resize(count);
        for (auto& r : requests) {
            size_t testCount;
            file >> r.id >> r.patient >> quoted(r.date)
                 >> quoted(r.provider) >> quoted(r.status) >> testCount;
            r.tests.resize(testCount);
            for (int& id : r.tests) file >> id;
        }

        file >> count;
        samples.resize(count);
        for (auto& s : samples)
            file >> s.id >> s.request >> s.test >> quoted(s.date)
                 >> quoted(s.time) >> quoted(s.condition)
                 >> quoted(s.section) >> quoted(s.status);

        file >> count;
        results.resize(count);
        for (auto& r : results) {
            size_t historyCount;
            file >> r.sample >> quoted(r.value) >> quoted(r.unit)
                 >> quoted(r.reference) >> historyCount;
            r.history.resize(historyCount);
            for (auto& item : r.history) file >> quoted(item);
        }

        file >> count;
        reports.resize(count);
        for (auto& r : reports)
            file >> r.request >> quoted(r.date) >> quoted(r.status);

        file >> count;
        payments.resize(count);
        for (auto& p : payments) file >> p.request >> p.total >> p.paid;

        if (!file) throw runtime_error("Saved file is incomplete or damaged.");
        cout << "Records loaded.\n";
    }

    void registerPatient() {
        Patient p;
        p.id = nextPatient++;
        p.name = ask("Name: ");
        p.age = number(ask("Age: "), 1);
        if (p.age > 120) throw runtime_error("Age must be 1 to 120.");
        p.contact = ask("Contact: ");
        p.address = ask("Address: ");
        patients.push_back(p);
        cout << "Patient ID: " << p.id << '\n';
    }

    void showPatients() {
        if (patients.empty()) {
            cout << "No patients registered.\n";
            return;
        }

        int id = number(ask("Patient ID (0 lists all): "));
        cout << left << setw(6) << "ID" << setw(24) << "NAME"
             << setw(8) << "AGE" << setw(20) << "CONTACT"
             << "ADDRESS\n";

        bool found = false;
        for (auto& p : patients) {
            if (id == 0 || p.id == id) {
                cout << left << setw(6) << p.id
                     << setw(24) << p.name.substr(0, 22)
                     << setw(8) << p.age
                     << setw(20) << p.contact.substr(0, 18)
                     << p.address << '\n';
                found = true;
            }
        }
        if (!found) cout << "Patient not found.\n";
    }

    void addTest() {
        Test t;
        t.id = nextTest++;
        t.name = ask("Test name: ");
        t.dept = number(ask("Department number: "));
        t.price = money(ask("Price: "));
        t.sample = ask("Sample type: ");
        t.hours = number(ask("Turnaround hours: "), 1);
        tests.push_back(t);
        cout << "Test ID: " << t.id << '\n';
    }

    void showTests() {
        if (tests.empty()) cout << "No tests in catalogue.\n";
        for (auto& t : tests)
            cout << t.id << " | " << t.name << " | $" << t.price
                 << " | " << t.sample << " | " << t.hours << " hours\n";
    }

    void createRequest() {
        int patientId = number(ask("Patient ID: "));
        if (!findId(patients, patientId))
            throw runtime_error("Patient not found.");

        Request r;
        r.id = nextRequest++;
        r.patient = patientId;
        r.date = ask("Request date: ");
        r.provider = ask("Referring provider: ");
        r.status = "Pending";

        showTests();
        while (true) {
            int testId = number(ask("Test ID (0 to finish): "));
            if (testId == 0) break;
            if (!findId(tests, testId)) throw runtime_error("Test not found.");
            if (find(r.tests.begin(), r.tests.end(), testId) != r.tests.end())
                throw runtime_error("Duplicate test in request.");
            r.tests.push_back(testId);
        }

        if (r.tests.empty()) throw runtime_error("Request needs at least one test.");
        requests.push_back(r);

        Payment payment{r.id, 0, 0};
        for (int id : r.tests) payment.total += findId(tests, id)->price;
        payments.push_back(payment);
        cout << "Request ID: " << r.id << "  Charges: $" << payment.total << '\n';
    }

    void listRequests() {
        if (requests.empty()) cout << "No requests.\n";
        for (auto& r : requests)
            cout << r.id << " | patient " << r.patient << " | " << r.date
                 << " | " << r.status << " | " << r.tests.size() << " test(s)\n";
    }

    void collectSamples() {
        int id = number(ask("Request ID: "));
        Request* r = findRequest(id);
        if (!r || r->status == "Cancelled")
            throw runtime_error("Active request not found.");

        for (int testId : r->tests) {
            Sample s;
            s.id = nextSample++;
            s.request = id;
            s.test = testId;
            s.date = ask("Collection date: ");
            s.time = ask("Collection time: ");
            s.condition = ask("Condition (Good/Unsatisfactory): ");
            s.status = "Collected";
            s.section = "Unassigned";
            samples.push_back(s);
            cout << "Sample ID: " << s.id << " for test " << testId << '\n';
        }
        r->status = "Collected";
    }

    void updateSampleStatus() {
        int id = number(ask("Sample ID: "));
        Sample* s = findSample(id);
        if (!s) throw runtime_error("Sample not found.");

        cout << "Status: " << s->status << " | condition: "
             << s->condition << " | section: " << s->section << '\n';
        cout << "1. Accept\n2. Reject\n3. Assign section\n4. Mark processing\n";

        int choice = number(ask("Choice: "));
        if (choice == 1 && s->status == "Collected") {
            s->status = "Accepted";
            s->condition = "Good";
        } else if (choice == 2 && s->status == "Collected") {
            s->status = "Rejected";
            s->condition = "Unsatisfactory";
        } else if (choice == 3 && s->status == "Accepted") {
            s->section = ask("Section: ");
        } else if (choice == 4 && s->status == "Accepted"
                   && s->section != "Unassigned") {
            s->status = "Processing";
        } else {
            throw runtime_error("That status change is not allowed.");
        }
    }

    void enterResult() {
        int id = number(ask("Sample ID: "));
        Sample* s = findSample(id);
        if (!s || s->status != "Processing")
            throw runtime_error("Only processing samples can receive results.");

        auto result = find_if(results.begin(), results.end(),
            [&](auto& item) { return item.sample == id; });

        if (result == results.end()) {
            results.push_back({id, ask("Result value: "), ask("Unit: "),
                               ask("Reference information: "), {}});
        } else {
            result->history.push_back(result->value + " " + result->unit);
            result->value = ask("Corrected value: ");
            result->unit = ask("Unit: ");
            result->reference = ask("Reference information: ");
        }

        s->status = "Completed";
        cout << "Result saved.\n";
    }
     
    void manageReport() {
        int id = number(ask("Request ID: "));
        Request* r = findRequest(id);
        if (!r) throw runtime_error("Request not found.");

        bool complete = true;
        for (auto& s : samples)
            if (s.request == id && s.status != "Completed") complete = false;
        if (!complete) throw runtime_error("All samples must be completed first.");

        auto report = find_if(reports.begin(), reports.end(),
            [&](auto& item) { return item.request == id; });

        if (report == reports.end()) {
            reports.push_back({id, ask("Report date: "), "Draft"});
            report = prev(reports.end());
        }

        cout << "Report " << id << " - " << report->status
             << "\nPatient ID: " << r->patient
             << "\nDate: " << report->date << '\n';

        for (int testId : r->tests) {
            Test* t = findId(tests, testId);
            cout << t->name << ": ";
            for (auto& s : samples) {
                if (s.request != id || s.test != testId) continue;
                for (auto& result : results)
                    if (result.sample == s.id)
                        cout << result.value << ' ' << result.unit
                             << " (ref: " << result.reference << ")";
            }
            cout << '\n';
        }

        cout << "1. Verify\n2. Release\n3. Mark collected\n0. Back\n";
        int choice = number(ask("Choice: "));
        if (choice == 1 && report->status == "Draft")
            report->status = "Verified";
        else if (choice == 2 && report->status == "Verified")
            report->status = "Released";
        else if (choice == 3 && report->status == "Released")
            report->status = "Collected";
        else if (choice != 0)
            throw runtime_error("Verify before release; release before collection.");
    }

    void paymentMenu() {
        int id = number(ask("Request ID: "));
        auto payment = find_if(payments.begin(), payments.end(),
            [&](auto& item) { return item.request == id; });
        if (payment == payments.end())
            throw runtime_error("Payment record not found.");

        cout << "Total $" << payment->total << " | paid $" << payment->paid
             << " | balance $" << payment->total - payment->paid << '\n';

        double amount = money(ask("Payment amount: "));
        if (amount > payment->total - payment->paid)
            throw runtime_error("Payment exceeds balance.");

        payment->paid += amount;
        cout << "Receipt for request " << id << ": $" << amount
             << " paid; balance $" << payment->total - payment->paid << '\n';
    }

    void summary() {
        cout << "Requests: " << requests.size()
             << " | Patients: " << patients.size()
             << " | Revenue received: $";

        double revenue = 0;
        for (auto& payment : payments) revenue += payment.paid;
        cout << revenue << "\nPending/processing samples:\n";

        bool any = false;
        for (auto& s : samples) {
            if (s.status == "Collected" || s.status == "Accepted"
                || s.status == "Processing") {
                cout << "Sample " << s.id << " - " << s.status << '\n';
                any = true;
            }
        }
        if (!any) cout << "None\n";

        cout << "Rejected samples:\n";
        any = false;
        for (auto& s : samples) {
            if (s.status == "Rejected") {
                cout << "Sample " << s.id << " - request " << s.request << '\n';
                any = true;
            }
        }
        if (!any) cout << "None\n";
    }

public:
    LabSystem() {
        try {
            load();
        } catch (const exception& error) {
            cerr << "Load warning: " << error.what() << '\n';
        }
    }  

    void run() {
        while (true) {
            cout << "\n=== MEDICAL LAB MANAGEMENT ===\n"
                 << "1. Register patient\n"
                 << "2. Search / display patients\n"
                 << "3. Add test to catalogue\n"
                 << "4. Show test catalogue\n"
                 << "5. Create test request\n"
                 << "6. View requests\n"
                 << "7. Collect samples\n"
                 << "8. Update sample status / section\n"
                 << "9. Enter or correct result\n"
                 << "10. Generate / verify / release report\n"
                 << "11. Make payment / print receipt\n"
                 << "12. Show laboratory summary\n"
                 << "13. Save records\n"
                 << "0. Save and exit\n";

            try {
                int choice = number(ask("Choice: "));
                switch (choice) {
                    case 1: registerPatient(); break;
                    case 2: showPatients(); break;
                    case 3: addTest(); break;
                    case 4: showTests(); break;
                    case 5: createRequest(); break;
                    case 6: listRequests(); break;
                    case 7: collectSamples(); break;
                    case 8: updateSampleStatus(); break;
                    case 9: enterResult(); break;
                    case 10: manageReport(); break;
                    case 11: paymentMenu(); break;
                    case 12: summary(); break;
                    case 13: save(); break;
                    case 0: save(); return;
                    default: cout << "Choose a listed option.\n";
                }
            } catch (const exception& error) {
                cout << "Error: " << error.what() << '\n';
            }
        }
    }
};

int main() {
    try {
        LabSystem lab;
        lab.run();
    } catch (const exception& error) {
        cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
