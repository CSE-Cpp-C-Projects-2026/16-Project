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
