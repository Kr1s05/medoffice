qt_add_executable(
    medoffice
    medoffice/main.cpp
    medoffice/AppContext.h
    medoffice/AppContext.cpp
    medoffice/AppointmentActions.h
    medoffice/AppointmentActions.cpp
    medoffice/Colors.h
    medoffice/ErrorBox.h
    medoffice/ErrorBox.cpp
    medoffice/MainWindow.h
    medoffice/MainWindow.cpp
    medoffice/Texts.h
    medoffice/Texts.cpp
    medoffice/forms/AllergyForm.h
    medoffice/forms/AllergyForm.cpp
    medoffice/forms/AppointmentForm.h
    medoffice/forms/AppointmentForm.cpp
    medoffice/forms/CancelSheetForm.h
    medoffice/forms/CancelSheetForm.cpp
    medoffice/forms/ConditionForm.h
    medoffice/forms/ConditionForm.cpp
    medoffice/forms/DoctorForm.h
    medoffice/forms/DoctorForm.cpp
    medoffice/forms/ExaminationForm.h
    medoffice/forms/ExaminationForm.cpp
    medoffice/forms/IntervalForm.h
    medoffice/forms/IntervalForm.cpp
    medoffice/forms/MedicationForm.h
    medoffice/forms/MedicationForm.cpp
    medoffice/forms/PatientForm.h
    medoffice/forms/PatientForm.cpp
    medoffice/forms/PrescriptionDialog.h
    medoffice/forms/PrescriptionDialog.cpp
    medoffice/models/AgendaModel.h
    medoffice/models/AgendaModel.cpp
    medoffice/models/AppointmentListModel.h
    medoffice/models/AppointmentListModel.cpp
    medoffice/models/DoctorTableModel.h
    medoffice/models/DoctorTableModel.cpp
    medoffice/models/ExaminationTableModel.h
    medoffice/models/ExaminationTableModel.cpp
    medoffice/models/PatientTableModel.h
    medoffice/models/PatientTableModel.cpp
    medoffice/tabs/DoctorsTab.h
    medoffice/tabs/DoctorsTab.cpp
    medoffice/tabs/ExaminationsTab.h
    medoffice/tabs/ExaminationsTab.cpp
    medoffice/tabs/PatientsTab.h
    medoffice/tabs/PatientsTab.cpp
    medoffice/tabs/ScheduleTab.h
    medoffice/tabs/ScheduleTab.cpp
    medoffice/widgets/DoctorCombo.h
    medoffice/widgets/DoctorCombo.cpp
    medoffice/widgets/PatientPicker.h
    medoffice/widgets/PatientPicker.cpp
)
target_include_directories(medoffice PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(medoffice PRIVATE libmedoffice Qt6::Widgets)
target_compile_options(medoffice PRIVATE -Wall -Wextra -Wpedantic)
# the imports read the nomenclatures from data/ next to the program
configure_file(${PROJECT_SOURCE_DIR}/data/CL011.tsv
               ${CMAKE_CURRENT_BINARY_DIR}/data/CL011.tsv COPYONLY)
configure_file(${PROJECT_SOURCE_DIR}/data/CL006.tsv
               ${CMAKE_CURRENT_BINARY_DIR}/data/CL006.tsv COPYONLY)
