/*
@licstart  The following is the entire license notice for the
JavaScript code in this file.

Copyright (C) 1997-2019 by Dimitri van Heesch

This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

@licend  The above is the entire license notice
for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "SLAMTEC Aurora Public Remote SDK", "index.html", [
    [ "SDK Setup and Usage", "index.html", null ],
    [ "Data Record Options and Status", "data_record_options.html", null ],
    [ "High-Resolution Image Streaming Tutorial", "md_doc_highres_image_streaming.html", [
      [ "Overview", "md_doc_highres_image_streaming.html#autotoc_md8", null ],
      [ "How It Works", "md_doc_highres_image_streaming.html#autotoc_md9", [
        [ "About the SDK", "index.html#autotoc_md56", null ],
        [ "Supported Platforms", "index.html#autotoc_md57", null ],
        [ "Getting Started", "index.html#autotoc_md58", [
          [ "Use SDK Demo Project", "index.html#autotoc_md59", null ],
          [ "Prerequisites", "index.html#autotoc_md60", null ],
          [ "Setup the include path", "index.html#autotoc_md61", null ],
          [ "Setup the library path and link the libraries", "index.html#autotoc_md62", [
            [ "Add the path that contains the pre-compiled dynamic libraries to your compiler's library path.", "index.html#autotoc_md63", null ],
            [ "Link the pre-compiled dynamic libraries to your project.", "index.html#autotoc_md64", null ]
          ] ],
          [ "Deployment", "index.html#autotoc_md65", null ]
        ] ],
        [ "Basic Usage", "index.html#autotoc_md66", null ],
        [ "Data Recorder Types", "data_record_options.html#autotoc_md0", null ],
        [ "Options and Status Format", "data_record_options.html#autotoc_md1", null ],
        [ "Recording Options", "data_record_options.html#autotoc_md2", [
          [ "Common Options", "data_record_options.html#autotoc_md3", null ],
          [ "Colmap Recorder Options", "data_record_options.html#autotoc_md4", null ]
        ] ],
        [ "Available Status", "data_record_options.html#autotoc_md5", [
          [ "Colmap Recorder Status", "data_record_options.html#autotoc_md6", null ]
        ] ],
        [ "Basic Principle", "md_doc_highres_image_streaming.html#autotoc_md10", null ],
        [ "Key Features", "md_doc_highres_image_streaming.html#autotoc_md11", null ],
        [ "Availability", "md_doc_highres_image_streaming.html#autotoc_md12", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_highres_image_streaming.html#autotoc_md13", [
        [ "Step 1: Include the Header", "md_doc_highres_image_streaming.html#autotoc_md14", null ],
        [ "Step 2: Subscribe", "md_doc_highres_image_streaming.html#autotoc_md15", null ],
        [ "Step 3: Fetch a Full-Resolution Frame", "md_doc_highres_image_streaming.html#autotoc_md16", null ],
        [ "Step 4: Map Keypoints Onto the Full-Resolution Image", "md_doc_highres_image_streaming.html#autotoc_md17", null ],
        [ "Step 5: Scale Back Down (Optional)", "md_doc_highres_image_streaming.html#autotoc_md18", null ],
        [ "Step 6: Unsubscribe", "md_doc_highres_image_streaming.html#autotoc_md19", null ]
      ] ],
      [ "Complete Example", "md_doc_highres_image_streaming.html#autotoc_md20", null ],
      [ "API Reference", "md_doc_highres_image_streaming.html#autotoc_md21", [
        [ "Functions", "md_doc_highres_image_streaming.html#autotoc_md22", null ]
      ] ],
      [ "Best Practices", "md_doc_highres_image_streaming.html#autotoc_md23", null ],
      [ "Troubleshooting", "md_doc_highres_image_streaming.html#autotoc_md24", [
        [ "No full-resolution frames arrive", "md_doc_highres_image_streaming.html#autotoc_md25", null ],
        [ "Keypoints appear offset on the full-resolution image", "md_doc_highres_image_streaming.html#autotoc_md26", null ],
        [ "The fetched frame does not match the tracking frame I expected", "md_doc_highres_image_streaming.html#autotoc_md27", null ]
      ] ],
      [ "See Also", "md_doc_highres_image_streaming.html#autotoc_md28", null ]
    ] ],
    [ "Localization Pause/Resume and Force Pose Tutorial", "md_doc_localization_pause_resume.html", [
      [ "Overview", "md_doc_localization_pause_resume.html#autotoc_md30", null ],
      [ "How It Works", "md_doc_localization_pause_resume.html#autotoc_md31", [
        [ "Basic Principle", "md_doc_localization_pause_resume.html#autotoc_md32", null ],
        [ "Key Features", "md_doc_localization_pause_resume.html#autotoc_md33", null ],
        [ "Important: Assert Is Not Verify", "md_doc_localization_pause_resume.html#autotoc_md34", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_localization_pause_resume.html#autotoc_md35", [
        [ "Step 1: Include the Header", "md_doc_localization_pause_resume.html#autotoc_md36", null ],
        [ "Step 2: Pause Localization", "md_doc_localization_pause_resume.html#autotoc_md37", [
          [ "C++ API (Recommended)", "md_doc_localization_pause_resume.html#autotoc_md38", null ],
          [ "C API", "md_doc_localization_pause_resume.html#autotoc_md39", null ]
        ] ],
        [ "Step 3: Watch the Device While It Is Paused", "md_doc_localization_pause_resume.html#autotoc_md40", null ],
        [ "Step 4: Resume", "md_doc_localization_pause_resume.html#autotoc_md41", null ],
        [ "Step 5: Confirm the Outcome", "md_doc_localization_pause_resume.html#autotoc_md42", null ]
      ] ],
      [ "Force Pose Without Pausing First", "md_doc_localization_pause_resume.html#autotoc_md43", null ],
      [ "Complete Example", "md_doc_localization_pause_resume.html#autotoc_md44", null ],
      [ "API Reference", "md_doc_localization_pause_resume.html#autotoc_md45", [
        [ "Recovery Options Structure", "md_doc_localization_pause_resume.html#autotoc_md46", null ],
        [ "Functions", "md_doc_localization_pause_resume.html#autotoc_md47", null ],
        [ "Status Fields", "md_doc_localization_pause_resume.html#autotoc_md48", null ]
      ] ],
      [ "Best Practices", "md_doc_localization_pause_resume.html#autotoc_md49", null ],
      [ "Troubleshooting", "md_doc_localization_pause_resume.html#autotoc_md50", [
        [ "The resume request succeeds but the device ends up lost", "md_doc_localization_pause_resume.html#autotoc_md51", null ],
        [ "The pose I supplied appears to be ignored", "md_doc_localization_pause_resume.html#autotoc_md52", null ],
        [ "The application appears to hang while paused", "md_doc_localization_pause_resume.html#autotoc_md53", null ],
        [ "A force pose request is refused", "md_doc_localization_pause_resume.html#autotoc_md54", null ]
      ] ],
      [ "See Also", "md_doc_localization_pause_resume.html#autotoc_md55", null ]
    ] ],
    [ "In-Device Persistent Map Tutorial", "md_doc_persistence_map.html", [
      [ "Overview", "md_doc_persistence_map.html#autotoc_md68", null ],
      [ "How It Works", "md_doc_persistence_map.html#autotoc_md69", [
        [ "Basic Principle", "md_doc_persistence_map.html#autotoc_md70", null ],
        [ "Key Features", "md_doc_persistence_map.html#autotoc_md71", null ],
        [ "Checking Support First", "md_doc_persistence_map.html#autotoc_md72", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_persistence_map.html#autotoc_md73", [
        [ "Step 1: Include the Header", "md_doc_persistence_map.html#autotoc_md74", null ],
        [ "Step 2: Inspect Storage and List Maps", "md_doc_persistence_map.html#autotoc_md75", null ],
        [ "Step 3: Save and Load", "md_doc_persistence_map.html#autotoc_md76", null ],
        [ "Step 4: Configure Auto-Load", "md_doc_persistence_map.html#autotoc_md77", null ],
        [ "Step 5: Add a Startup Pose", "md_doc_persistence_map.html#autotoc_md78", null ],
        [ "Step 6: Read Back What Is Configured", "md_doc_persistence_map.html#autotoc_md79", null ]
      ] ],
      [ "How POI Mode Resolves", "md_doc_persistence_map.html#autotoc_md80", null ],
      [ "Complete Example", "md_doc_persistence_map.html#autotoc_md81", null ],
      [ "API Reference", "md_doc_persistence_map.html#autotoc_md82", [
        [ "Auto-Load Options Structure", "md_doc_persistence_map.html#autotoc_md83", null ],
        [ "Functions", "md_doc_persistence_map.html#autotoc_md84", null ]
      ] ],
      [ "Best Practices", "md_doc_persistence_map.html#autotoc_md85", null ],
      [ "Troubleshooting", "md_doc_persistence_map.html#autotoc_md86", [
        [ "Auto-load runs but the startup pose is not applied", "md_doc_persistence_map.html#autotoc_md87", null ],
        [ "A saved map cannot be loaded again", "md_doc_persistence_map.html#autotoc_md88", null ],
        [ "The map list is empty on a device that should have maps", "md_doc_persistence_map.html#autotoc_md89", null ]
      ] ],
      [ "See Also", "md_doc_persistence_map.html#autotoc_md90", null ]
    ] ],
    [ "POI (Point of Interest) Tutorial", "md_doc_poi.html", [
      [ "Overview", "md_doc_poi.html#autotoc_md92", null ],
      [ "How It Works", "md_doc_poi.html#autotoc_md93", [
        [ "Basic Principle", "md_doc_poi.html#autotoc_md94", null ],
        [ "Key Features", "md_doc_poi.html#autotoc_md95", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_poi.html#autotoc_md96", [
        [ "Step 1: Include the Header", "md_doc_poi.html#autotoc_md97", null ],
        [ "Step 2: Add a POI", "md_doc_poi.html#autotoc_md98", null ],
        [ "Step 3: Read POIs Back", "md_doc_poi.html#autotoc_md99", null ],
        [ "Step 4: Modify a POI", "md_doc_poi.html#autotoc_md100", null ],
        [ "Step 5: Remove POIs", "md_doc_poi.html#autotoc_md101", null ],
        [ "Step 6: Persist Them", "md_doc_poi.html#autotoc_md102", null ]
      ] ],
      [ "Batch Operations", "md_doc_poi.html#autotoc_md103", null ],
      [ "Using a POI as a Force Pose Target", "md_doc_poi.html#autotoc_md104", null ],
      [ "Complete Example", "md_doc_poi.html#autotoc_md105", null ],
      [ "API Reference", "md_doc_poi.html#autotoc_md106", [
        [ "Data Types", "md_doc_poi.html#autotoc_md107", null ],
        [ "Functions", "md_doc_poi.html#autotoc_md108", null ]
      ] ],
      [ "Best Practices", "md_doc_poi.html#autotoc_md109", null ],
      [ "Troubleshooting", "md_doc_poi.html#autotoc_md110", [
        [ "POIs disappear after a restart", "md_doc_poi.html#autotoc_md111", null ],
        [ "A POI is at the wrong place after a loop closure", "md_doc_poi.html#autotoc_md112", null ],
        [ "<tt>getByName</tt> finds nothing that clearly exists", "md_doc_poi.html#autotoc_md113", null ]
      ] ],
      [ "See Also", "md_doc_poi.html#autotoc_md114", null ]
    ] ],
    [ "Pose Augmentation Tutorial", "md_doc_pose_augmentation.html", [
      [ "Overview", "md_doc_pose_augmentation.html#autotoc_md116", null ],
      [ "How It Works", "md_doc_pose_augmentation.html#autotoc_md117", [
        [ "Basic Principle", "md_doc_pose_augmentation.html#autotoc_md118", null ],
        [ "Operation Modes", "md_doc_pose_augmentation.html#autotoc_md119", null ]
      ] ],
      [ "Benefits and Drawbacks", "md_doc_pose_augmentation.html#autotoc_md120", [
        [ "Benefits", "md_doc_pose_augmentation.html#autotoc_md121", null ],
        [ "Drawbacks", "md_doc_pose_augmentation.html#autotoc_md122", null ],
        [ "When to Use Pose Augmentation", "md_doc_pose_augmentation.html#autotoc_md123", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_pose_augmentation.html#autotoc_md124", [
        [ "Step 1: Include the Header", "md_doc_pose_augmentation.html#autotoc_md125", null ],
        [ "Step 2: Create Session and Connect", "md_doc_pose_augmentation.html#autotoc_md126", [
          [ "C++ API (Recommended)", "md_doc_pose_augmentation.html#autotoc_md127", null ],
          [ "C API", "md_doc_pose_augmentation.html#autotoc_md128", null ]
        ] ],
        [ "Step 3: Configure and Start Pose Augmentation", "md_doc_pose_augmentation.html#autotoc_md129", [
          [ "C++ API", "md_doc_pose_augmentation.html#autotoc_md130", null ],
          [ "C API", "md_doc_pose_augmentation.html#autotoc_md131", null ]
        ] ],
        [ "Step 4: Receive Pose Updates", "md_doc_pose_augmentation.html#autotoc_md132", null ],
        [ "Step 5: Stop Pose Augmentation", "md_doc_pose_augmentation.html#autotoc_md133", [
          [ "C++ API", "md_doc_pose_augmentation.html#autotoc_md134", null ],
          [ "C API", "md_doc_pose_augmentation.html#autotoc_md135", null ]
        ] ]
      ] ],
      [ "Configuration Options", "md_doc_pose_augmentation.html#autotoc_md136", [
        [ "Output Frequency", "md_doc_pose_augmentation.html#autotoc_md137", null ],
        [ "Pose Smoothing", "md_doc_pose_augmentation.html#autotoc_md138", null ]
      ] ],
      [ "Complete Example", "md_doc_pose_augmentation.html#autotoc_md139", null ],
      [ "Polling vs Callback", "md_doc_pose_augmentation.html#autotoc_md140", null ],
      [ "Troubleshooting", "md_doc_pose_augmentation.html#autotoc_md141", [
        [ "No Pose Updates Received", "md_doc_pose_augmentation.html#autotoc_md142", null ],
        [ "Noisy or Jittery Poses", "md_doc_pose_augmentation.html#autotoc_md143", null ],
        [ "High CPU Usage", "md_doc_pose_augmentation.html#autotoc_md144", null ],
        [ "Pose Drift", "md_doc_pose_augmentation.html#autotoc_md145", null ]
      ] ],
      [ "API Reference", "md_doc_pose_augmentation.html#autotoc_md146", [
        [ "Configuration Structure", "md_doc_pose_augmentation.html#autotoc_md147", null ],
        [ "Functions", "md_doc_pose_augmentation.html#autotoc_md148", null ]
      ] ],
      [ "Best Practices", "md_doc_pose_augmentation.html#autotoc_md149", null ],
      [ "See Also", "md_doc_pose_augmentation.html#autotoc_md150", null ]
    ] ],
    [ "Semantic Segmentation Bounding Boxes Tutorial", "md_doc_segmentation_bounding_boxes.html", [
      [ "Overview", "md_doc_segmentation_bounding_boxes.html#autotoc_md153", null ],
      [ "How It Works", "md_doc_segmentation_bounding_boxes.html#autotoc_md154", [
        [ "Basic Principle", "md_doc_segmentation_bounding_boxes.html#autotoc_md155", null ],
        [ "Key Features", "md_doc_segmentation_bounding_boxes.html#autotoc_md156", null ],
        [ "Support Is Per Model, Not Per Device", "md_doc_segmentation_bounding_boxes.html#autotoc_md157", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_segmentation_bounding_boxes.html#autotoc_md158", [
        [ "Step 1: Include the Header", "md_doc_segmentation_bounding_boxes.html#autotoc_md159", null ],
        [ "Step 2: Confirm Segmentation Is Available", "md_doc_segmentation_bounding_boxes.html#autotoc_md160", null ],
        [ "Step 3: Fetch a Frame With Its Boxes", "md_doc_segmentation_bounding_boxes.html#autotoc_md161", null ],
        [ "Step 4: Resolve Class Names", "md_doc_segmentation_bounding_boxes.html#autotoc_md162", null ]
      ] ],
      [ "Complete Example", "md_doc_segmentation_bounding_boxes.html#autotoc_md163", null ],
      [ "API Reference", "md_doc_segmentation_bounding_boxes.html#autotoc_md164", [
        [ "Data Types", "md_doc_segmentation_bounding_boxes.html#autotoc_md165", null ],
        [ "Functions", "md_doc_segmentation_bounding_boxes.html#autotoc_md166", null ]
      ] ],
      [ "Best Practices", "md_doc_segmentation_bounding_boxes.html#autotoc_md167", null ],
      [ "Troubleshooting", "md_doc_segmentation_bounding_boxes.html#autotoc_md168", [
        [ "<tt>bounding_box_count</tt> is always zero", "md_doc_segmentation_bounding_boxes.html#autotoc_md169", null ],
        [ "Boxes do not line up with the image", "md_doc_segmentation_bounding_boxes.html#autotoc_md170", null ],
        [ "Boxes seem to belong to an earlier frame", "md_doc_segmentation_bounding_boxes.html#autotoc_md171", null ]
      ] ],
      [ "See Also", "md_doc_segmentation_bounding_boxes.html#autotoc_md172", null ]
    ] ],
    [ "Time Synchronization Tutorial", "md_doc_timesync.html", [
      [ "Overview", "md_doc_timesync.html#autotoc_md174", null ],
      [ "How It Works", "md_doc_timesync.html#autotoc_md175", [
        [ "Basic Principle", "md_doc_timesync.html#autotoc_md176", null ],
        [ "Key Features", "md_doc_timesync.html#autotoc_md177", null ]
      ] ],
      [ "Quick Start Guide", "md_doc_timesync.html#autotoc_md178", [
        [ "Step 1: Include the Header", "md_doc_timesync.html#autotoc_md179", null ],
        [ "Step 2: Create and Configure Client", "md_doc_timesync.html#autotoc_md180", [
          [ "C++ API (Recommended)", "md_doc_timesync.html#autotoc_md181", null ],
          [ "C API", "md_doc_timesync.html#autotoc_md182", null ]
        ] ],
        [ "Step 3: Translate Timestamps", "md_doc_timesync.html#autotoc_md183", [
          [ "C++ API", "md_doc_timesync.html#autotoc_md184", null ],
          [ "C API", "md_doc_timesync.html#autotoc_md185", null ]
        ] ],
        [ "Step 4: Monitor Quality (Optional)", "md_doc_timesync.html#autotoc_md186", [
          [ "C++ API", "md_doc_timesync.html#autotoc_md187", null ],
          [ "C API", "md_doc_timesync.html#autotoc_md188", null ]
        ] ],
        [ "Step 5: Cleanup", "md_doc_timesync.html#autotoc_md189", [
          [ "C++ API", "md_doc_timesync.html#autotoc_md190", null ],
          [ "C API", "md_doc_timesync.html#autotoc_md191", null ]
        ] ]
      ] ],
      [ "Complete Example", "md_doc_timesync.html#autotoc_md192", null ],
      [ "Configuration Options", "md_doc_timesync.html#autotoc_md193", null ],
      [ "Best Practices", "md_doc_timesync.html#autotoc_md194", null ],
      [ "Troubleshooting", "md_doc_timesync.html#autotoc_md195", [
        [ "Initialization Fails", "md_doc_timesync.html#autotoc_md196", null ],
        [ "Poor Synchronization Quality", "md_doc_timesync.html#autotoc_md197", null ],
        [ "Translation Returns Error", "md_doc_timesync.html#autotoc_md198", null ]
      ] ],
      [ "Support", "md_doc_timesync.html#autotoc_md199", null ]
    ] ],
    [ "Modules", "modules.html", "modules" ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", "functions_func" ],
        [ "Variables", "functions_vars.html", "functions_vars" ],
        [ "Typedefs", "functions_type.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
".html",
"classrp_1_1standalone_1_1aurora_1_1RemoteController.html#ad20a80ebfd122e06796cdc3fa9ba5e3a",
"classrp_1_1standalone_1_1aurora_1_1SDKServerConnectionDesc.html#a41e4aaa124883e6aa95f3c14605fd161",
"group__DataProvider__Operations.html#ga8e801dc0acc27df3a354d99985038602",
"group__SDK__Basic__Data__Types.html#gga68edecad837d258e1b32a41dd8aade93af8f24fb1ec264d0d07d274960893e891",
"md_doc_poi.html#autotoc_md92",
"struct__slamtec__aurora__sdk__keyframe__desc__t.html",
"structrp_1_1standalone_1_1aurora_1_1RemoteCameraMaskImage.html#a7e55f68e8cfc5827161478f683439757"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';